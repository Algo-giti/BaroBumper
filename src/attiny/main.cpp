// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// BaroBumper on ATtiny45/85: BMP280 in, bumper output (open drain) out.
// Same bumper logic as the ESP32 (lib/bumper), settings from the EEPROM.
// 8 MHz internal clock, 3.3 V. Wiring: docs/Verdrahtung.md, fuses: docs/Technik.md

#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/wdt.h>
#include <util/atomic.h>
#include <util/delay.h>

#include "attiny_config.h"
#include "attiny_fuses.h"
#include "bmp280_calc.h"
#include "bumper.h"
#include "i2c.h"
#include "pins.h"

static_assert(F_CPU == 8000000UL, "timer and I2C are calculated for 8 MHz");

// Cross-check of our fuse values: names from avr-libc, numbers from platformio.ini.
static_assert(attiny::FUSE_LOW == (FUSE_SUT0 & FUSE_CKSEL3 & FUSE_CKSEL2 & FUSE_CKSEL0), "low fuse");
static_assert(attiny::FUSE_HIGH == (FUSE_SPIEN & FUSE_EESAVE & FUSE_BODLEVEL1), "high fuse");
static_assert(attiny::FUSE_LOW == PIO_LFUSE && attiny::FUSE_HIGH == PIO_HFUSE &&
              attiny::FUSE_EXT == PIO_EFUSE, "fuses in platformio.ini differ");

using bumper::State;

static volatile uint32_t ms;
static bumper::Logic logic;
static bmp280::Calib calib;
static uint8_t sensorAddr;  // 0 = no sensor
static bool wasMeasuring;

// Runs before main(): output triggered and watchdog on as early as possible.
// After a watchdog reset the watchdog is still running with its shortest time.
extern "C" void earlyInit() __attribute__((naked, used, section(".init3")));
void earlyInit() {
  DDRB |= _BV(PIN_OUT);
  MCUSR = 0;
  wdt_enable(WDTO_250MS);
}

ISR(TIMER0_COMPA_vect) { ms++; }

static uint32_t millis() {
  uint32_t t;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = ms; }
  return t;
}

static void startTimer() {
  TCCR0A = _BV(WGM01);             // CTC
  OCR0A = F_CPU / 64 / 1000 - 1;   // 1 ms
  TIMSK = _BV(OCIE0A);
  TCCR0B = _BV(CS01) | _BV(CS00);  // clock / 64
  sei();
}

// PORTB bit stays 0: low = triggered, high impedance = free.
static void apply(State s) {
  if (s == State::Free) DDRB &= ~_BV(PIN_OUT); else DDRB |= _BV(PIN_OUT);
}

static bool loadConfig(bumper::Config& c) {
  uint8_t raw[attiny::CONFIG_LEN];
  eeprom_read_block(raw, (const void*)(uint16_t)attiny::CONFIG_ADDR, sizeof(raw));
  return attiny::decodeConfig(raw, c);
}

static bool probe(uint8_t addr) {
  using namespace bmp280;
  uint8_t raw[CALIB_LEN];
  if (!i2c::read(addr, REG_ID, raw, 1) || !knownId(raw[0])) return false;

  i2c::write(addr, REG_RESET, RESET_VALUE);
  _delay_ms(5);
  uint8_t tries = 20;
  do {  // wait for NVM copy
    _delay_ms(1);
    if (!i2c::read(addr, REG_STATUS, raw, 1)) return false;
  } while ((raw[0] & STATUS_IM_UPDATE) && --tries);

  // config must be written before entering normal mode
  return i2c::read(addr, REG_CALIB, raw, CALIB_LEN) && parseCalib(raw, calib) &&
         i2c::write(addr, REG_CONFIG, CONFIG_VALUE) &&
         i2c::write(addr, REG_CTRL_MEAS, CTRL_MEAS_VALUE);
}

static void initSensor() {
  i2c::recover();
  wasMeasuring = false;
  sensorAddr = probe(0x76) ? 0x76 : probe(0x77) ? 0x77 : 0;
}

enum class Poll : uint8_t { Idle, Valid, Error };

static Poll pollSensor() {
  uint8_t raw[bmp280::DATA_LEN];
  if (!i2c::read(sensorAddr, bmp280::REG_STATUS, raw, 1)) {
    return Poll::Error;
  }
  // A new result is ready when the "measuring" bit drops from 1 to 0.
  const bool measuring = raw[0] & bmp280::STATUS_MEASURING;
  const bool ready = wasMeasuring && !measuring;
  wasMeasuring = measuring;
  if (!ready) return Poll::Idle;

  const uint32_t pa =
      i2c::read(sensorAddr, bmp280::REG_DATA, raw, sizeof(raw)) ? bmp280::pressurePa(raw, calib) : 0;
  if (!bumper::validPa(pa)) return Poll::Error;
  logic.update(pa, millis());
  return Poll::Valid;
}

int main() {
  startTimer();

  bumper::Config c;
  if (!loadConfig(c)) {
    for (;;) wdt_reset();  // not taught: output stays triggered
  }

  initSensor();
  uint32_t lastOk = millis();  // last valid value or attempt to set up the sensor
  logic.begin(c, lastOk);

  for (;;) {
    wdt_reset();
    const Poll result = sensorAddr ? pollSensor() : Poll::Idle;
    const uint32_t now = millis();
    if (result == Poll::Valid) lastOk = now;
    apply(logic.tick(now));

    // Read error, sensor silent (e.g. restarted without its settings) or missing
    if (result == Poll::Error ||
        now - lastOk >= (sensorAddr ? bmp280::STALL_MS : bmp280::RETRY_MS)) {
      initSensor();
      lastOk = millis();
    }
  }
}
