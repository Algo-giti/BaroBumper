// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// BaroBumper – bumper logic, output and web interface
//
// Serial 115200:
//   "<ms>\t<Pa>"        one line per new measurement (toggle with key 's')
//   "# rate <n>/s"      once per second: measurements counted in the last second
//   "# state: ..."      on every state change
//   "# dropout ..."     I2C error, settings registers of the sensor
//
// Measurement, bumper logic and output run in loop() on core 1 and never wait
// for the network: samples go into a lock-free ring buffer, the web task on
// core 0 sends them.

#include <Arduino.h>
#include "bmp280.h"
#include "bmp280_calc.h"
#include "bumper.h"
#include "learning.h"
#include "programmer.h"
#include "samples.h"
#include "settings.h"
#include "web.h"

using bumper::State;

SampleRing<512> g_samples;
std::atomic<uint32_t> g_rate{0};
std::atomic<bool> g_serialOut{true};  // default: per-sample serial output on
std::atomic<uint8_t> g_state{(uint8_t)State::Triggered};
std::atomic<uint32_t> g_zeroPa{0};
std::atomic<bool> g_zeroRequest{false};

constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;
constexpr int PIN_OUT = 17;  // open drain: LOW = triggered, high impedance = free
constexpr uint32_t I2C_CLOCK = 400000;
constexpr uint32_t REPORT_MS = 1000;  // sensor messages at most this often

static bumper::Logic logic;
static bool sensorFound = false;
static uint32_t lastInit = 0;
static uint32_t lastValid = 0;
static bool wasMeasuring = false;
static uint32_t sampleCount = 0;
static uint32_t rateWindowStart = 0;

// Drives the output and publishes state and zero point for the web interface.
static void apply(State s) {
  digitalWrite(PIN_OUT, s == State::Free ? HIGH : LOW);
  g_zeroPa = logic.zeroPa();
  if (g_state.exchange((uint8_t)s) != (uint8_t)s) {
    Serial.printf("# state: %s\n", s == State::Free        ? "clear"
                                   : s == State::Triggered ? "triggered"
                                                           : "sensor fault");
  }
}

// Called by the driver before every transfer: the output goes LOW in time even
// while the sensor is being set up again.
static void watchDeadline() { apply(logic.tick(millis())); }

// Anything but "no acknowledge" (timeout, driver state) means the bus is stuck.
static bool restartStuckBus() {
  const int err = bmp280::lastError().err;
  if (err == ESP_OK || err == ESP_FAIL) return false;
  bmp280::restartBus();
  return true;
}

static bool initSensor() {
  uint8_t addr = bmp280::begin();
  sensorFound = addr != 0;
  wasMeasuring = false;
  lastInit = millis();
  return sensorFound;
}

static void searchSensor() {
  static uint32_t lastReport = 0;
  const bool found = initSensor();
  const bmp280::Error e = bmp280::firstProbeError();
  if (found) {
    lastReport = 0;
    Serial.println("# BMP280 found, normal mode, osrs x1/x1, IIR off, t_sb 0.5 ms");
    if (e.err) Serial.printf("# first attempt: I2C error %d at register 0x%02X\n", e.err, e.reg);
  } else if (lastReport == 0 || lastInit - lastReport >= REPORT_MS) {
    lastReport = lastInit;
    Serial.printf("# BMP280 not found at 0x76/0x77, retrying (I2C error %d)\n", e.err);
  }
}

// Read error, unusable value or no value at all: looks at the settings of the
// sensor first (disturbed bus or restarted sensor?), then sets it up again.
static void recoverSensor(const char* reason) {
  static uint32_t lastReport = 0, count = 0;
  const bmp280::Error e = bmp280::lastError();
  const uint32_t t = millis();
  uint8_t ctrlMeas = 0, config = 0;
  bool known = false, busRestarted = false;
  for (uint8_t i = 0; i < 5 && !known; i++) {  // a restarting sensor needs about 2 ms
    if (i) delay(1);
    busRestarted |= restartStuckBus();
    known = bmp280::readSetup(ctrlMeas, config);
  }
  const bool found = initSensor();

  count++;
  if (lastReport && t - lastReport < REPORT_MS) return;  // never flood the serial output
  lastReport = t;
  Serial.printf("# dropout %lu: %s, I2C error %d at register 0x%02X, %lu ms after the last value, %s%s\n",
                (unsigned long)count, reason, e.err, e.reg, (unsigned long)(t - lastValid),
                busRestarted ? "I2C restarted, " : "", found ? "set up again" : "sensor does not answer");
  if (known) {
    const bmp280::Setup s = bmp280::checkSetup(ctrlMeas, config);
    Serial.printf("# registers: ctrl_meas 0x%02X, config 0x%02X = %s\n", ctrlMeas, config,
                  s == bmp280::Setup::Ours    ? "our settings, bus disturbed"
                  : s == bmp280::Setup::Reset ? "defaults, the sensor has restarted"
                                              : "unknown");
  } else {
    Serial.println("# registers: not readable");
  }
}

static void pollSensor() {
  bool m;
  if (!bmp280::measuring(m)) {
    recoverSensor("read error");
    return;
  }
  // A new result is ready when the "measuring" bit drops from 1 to 0.
  if (wasMeasuring && !m) {
    uint32_t p = bmp280::readPressurePa();
    if (!bumper::validPa(p)) {
      recoverSensor(bmp280::lastError().err ? "read error" : "no valid reading");
      return;
    }
    uint32_t t = millis();
    const State s = logic.update(p, t);
    apply(s);
    learning::update(p, logic.zeroPa(), s, t);
    lastValid = t;
    g_samples.push({t, p});
    if (g_serialOut) Serial.printf("%lu\t%lu\n", (unsigned long)t, (unsigned long)p);
    sampleCount++;
  }
  wasMeasuring = m;
}

void setup() {
  // Output first: triggered until the first zero point is known.
  pinMode(PIN_OUT, OUTPUT_OPEN_DRAIN);
  digitalWrite(PIN_OUT, LOW);
  programmer::begin();
  Serial.setTxBufferSize(2048);  // printing must not hold up the measurement
  Serial.begin(115200);
  delay(200);
  settings::begin();
  learning::begin();
  logic.begin(settings::get(), millis());
  bmp280::start(PIN_SDA, PIN_SCL, I2C_CLOCK, watchDeadline);
  web::start();
  searchSensor();
  lastValid = rateWindowStart = millis();
}

void loop() {
  const bool stored = settings::changed();
  const bool trial = learning::tick(millis());
  if (stored || trial) logic.setConfig(learning::config());
  if (g_zeroRequest.exchange(false)) logic.resetZero();

  if (sensorFound) pollSensor();
  apply(logic.tick(millis()));

  // Sensor missing, or silent without a read error (restarted, lost its settings)
  uint32_t now = millis();
  if (!sensorFound) {
    if (now - lastInit >= bmp280::RETRY_MS) {
      restartStuckBus();
      searchSensor();
    }
  } else if (now - lastValid >= bmp280::STALL_MS && now - lastInit >= bmp280::STALL_MS) {
    recoverSensor("no new readings");
  }

  // Key 's' toggles the per-sample serial output (rate line stays).
  if (Serial.available() && Serial.read() == 's') {
    g_serialOut = !g_serialOut;
    Serial.printf("# serial output %s\n", g_serialOut ? "on" : "off");
  }

  now = millis();
  if (now - rateWindowStart >= 1000) {
    Serial.printf("# rate %lu/s\n", (unsigned long)sampleCount);
    g_rate = sampleCount;
    sampleCount = 0;
    rateWindowStart = now;
  }
}
