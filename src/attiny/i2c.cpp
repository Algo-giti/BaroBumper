// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "i2c.h"

#include <avr/io.h>
#include <util/delay.h>

#include "pins.h"

namespace i2c {

namespace {

bool failed;  // sticky within one transfer

// PORTB bits stay 0: DDR = 1 pulls the line low, DDR = 0 releases it.
void sdaLow() { DDRB |= _BV(PIN_SDA); }
void sdaRelease() { DDRB &= ~_BV(PIN_SDA); }
void sclLow() { DDRB |= _BV(PIN_SCL); }

void pause() { _delay_us(2); }

void sclHigh() {
  DDRB &= ~_BV(PIN_SCL);
  uint8_t n = 255;  // about 200 us; after a timeout the rest runs without waiting
  while (!failed && !(PINB & _BV(PIN_SCL))) {
    if (--n == 0) failed = true;
  }
  pause();
}

// Also a repeated start: expects SCL low or idle.
void start() {
  sdaRelease();
  pause();
  sclHigh();
  if (!(PINB & _BV(PIN_SDA))) failed = true;  // SDA stuck low
  sdaLow();
  pause();
  sclLow();
}

// Expects SCL low.
void stop() {
  sdaLow();
  pause();
  sclHigh();
  sdaRelease();
  pause();
}

// Sends one bit and returns the level on the bus (send 1 to receive).
bool bit(bool b) {
  if (b) sdaRelease(); else sdaLow();
  pause();
  sclHigh();
  const bool in = PINB & _BV(PIN_SDA);
  sclLow();
  return in;
}

uint8_t shift(uint8_t v) {
  for (uint8_t i = 0; i < 8; i++) {
    const bool in = bit(v & 0x80);
    v = (uint8_t)(v << 1) | in;
  }
  return v;
}

void send(uint8_t v) {
  shift(v);
  if (bit(true)) failed = true;  // no acknowledge
}

void begin(uint8_t addr, uint8_t reg) {
  failed = false;
  start();
  send(addr << 1);
  send(reg);
}

}  // namespace

void recover() {
  failed = false;
  for (uint8_t i = 0; i < 9; i++) {  // clock until the sensor lets go of SDA
    sclLow();
    pause();
    if (PINB & _BV(PIN_SDA)) break;
    sclHigh();
  }
  sclLow();
  stop();
}

bool read(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len) {
  begin(addr, reg);
  if (!failed) {
    start();
    send((addr << 1) | 1);
    while (!failed && len--) {
      *buf++ = shift(0xFF);
      bit(len == 0);  // acknowledge all but the last byte
    }
  }
  stop();
  return !failed;
}

bool write(uint8_t addr, uint8_t reg, uint8_t val) {
  begin(addr, reg);
  send(val);
  stop();
  return !failed;
}

}  // namespace i2c
