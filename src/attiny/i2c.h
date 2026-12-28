// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// I2C master on PB0/PB2, bit-banged open drain, about 100-150 kHz.
// Every call ends in bounded time, whatever the bus does. Needs external pull-ups.
#pragma once
#include <stdint.h>

namespace i2c {

// Frees a sensor that is stuck in the middle of a transfer (e.g. after a watchdog reset).
void recover();

// Both return false on error (no answer, line stuck low).
bool read(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len);
bool write(uint8_t addr, uint8_t reg, uint8_t val);

}  // namespace i2c
