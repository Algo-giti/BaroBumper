// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "bmp280.h"

#include <Arduino.h>
#include <esp32-hal-i2c.h>  // instead of Wire: that hides the error code when reading

#include "bmp280_calc.h"

namespace bmp280 {

namespace {

constexpr uint8_t PORT = 0;
constexpr uint32_t TIMEOUT_MS = 10;

int pinSda, pinScl;
uint32_t busClock;
void (*onIdle)();

uint8_t addr = 0;
Error last = {};
Error firstProbe = {};

Calib calib;

bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
  onIdle();
  size_t n = 0;
  last = {i2cWriteReadNonStop(PORT, addr, &reg, 1, buf, len, TIMEOUT_MS, &n), reg};
  return last.err == ESP_OK;
}

bool writeReg(uint8_t reg, uint8_t val) {
  onIdle();
  const uint8_t raw[2] = {reg, val};
  last = {i2cWrite(PORT, addr, raw, sizeof(raw), TIMEOUT_MS), reg};
  return last.err == ESP_OK;
}

void wait(uint8_t ms) {
  while (ms--) {
    delay(1);
    onIdle();
  }
}

bool readCalibration() {
  uint8_t c[CALIB_LEN];
  return readRegs(REG_CALIB, c, sizeof(c)) && parseCalib(c, calib);
}

bool probe(uint8_t a) {
  addr = a;
  uint8_t id;
  if (!readRegs(REG_ID, &id, 1)) return false;
  if (!knownId(id)) return false;

  writeReg(REG_RESET, RESET_VALUE);
  wait(5);
  uint8_t st = STATUS_IM_UPDATE;
  for (uint8_t i = 0; i < 20 && (st & STATUS_IM_UPDATE); i++) {  // wait for NVM copy (im_update)
    if (!readRegs(REG_STATUS, &st, 1)) return false;
    wait(1);
  }
  if (!readCalibration()) return false;
  // config must be written before entering normal mode
  return writeReg(REG_CONFIG, CONFIG_VALUE) && writeReg(REG_CTRL_MEAS, CTRL_MEAS_VALUE);
}

}  // namespace

void start(int sda, int scl, uint32_t clock, void (*idle)()) {
  pinSda = sda;
  pinScl = scl;
  busClock = clock;
  onIdle = idle;
  i2cInit(PORT, sda, scl, clock);
}

void restartBus() {
  if (i2cIsInit(PORT)) i2cDeinit(PORT);
  // Clock by hand until the sensor lets go of SDA, then a stop condition.
  digitalWrite(pinSda, HIGH);
  digitalWrite(pinScl, HIGH);
  pinMode(pinSda, INPUT_PULLUP | OUTPUT_OPEN_DRAIN);
  pinMode(pinScl, INPUT_PULLUP | OUTPUT_OPEN_DRAIN);
  for (uint8_t i = 0; i < 9 && digitalRead(pinSda) == LOW; i++) {
    digitalWrite(pinScl, LOW);
    delayMicroseconds(5);
    digitalWrite(pinScl, HIGH);
    delayMicroseconds(5);
  }
  digitalWrite(pinScl, LOW);
  delayMicroseconds(5);
  digitalWrite(pinSda, LOW);
  delayMicroseconds(5);
  digitalWrite(pinScl, HIGH);
  delayMicroseconds(5);
  digitalWrite(pinSda, HIGH);
  delayMicroseconds(5);
  i2cInit(PORT, pinSda, pinScl, busClock);
}

uint8_t begin() {
  // A sensor without proper GND is dead while the bus is idle and only answers
  // the second attempt (measured, see docs/Fehlersuche.md).
  for (uint8_t i = 0; i < 4; i++) {
    const bool ok = probe(0x76 + i % 2);
    if (i == 0) firstProbe = last;
    if (ok) return addr;
  }
  addr = 0;
  return 0;
}

bool measuring(bool& busy) {
  uint8_t st;
  if (!readRegs(REG_STATUS, &st, 1)) return false;
  busy = st & STATUS_MEASURING;
  return true;
}

uint32_t readPressurePa() {
  uint8_t d[DATA_LEN];
  return readRegs(REG_DATA, d, sizeof(d)) ? pressurePa(d, calib) : 0;
}

bool readSetup(uint8_t& ctrlMeas, uint8_t& config) {
  uint8_t r[2];  // REG_CTRL_MEAS, REG_CONFIG
  if (!readRegs(REG_CTRL_MEAS, r, sizeof(r))) return false;
  ctrlMeas = r[0];
  config = r[1];
  return true;
}

Error lastError() { return last; }
Error firstProbeError() { return firstProbe; }

}  // namespace bmp280
