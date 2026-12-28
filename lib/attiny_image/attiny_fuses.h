// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Fuses of ATtiny45/85, datasheet 2586Q tables 6-6, 6-7, 20-3..20-5, 21-7.
// A programmed fuse bit is 0. Explanation: docs/Technik.md
#pragma once
#include <stdint.h>

namespace attiny {

constexpr uint8_t FUSE_LOW = 0xE2;   // 8 MHz internal, no divider, start-up 64 ms
constexpr uint8_t FUSE_HIGH = 0xD5;  // reset pin + ISP on, EEPROM kept, brown-out 2.7 V
constexpr uint8_t FUSE_EXT = 0xFF;   // no self-programming

// Otherwise the chip could only be recovered with high-voltage programming.
constexpr bool keepsIsp(uint8_t high) {
  return (high & 0x80)       // RSTDISBL unprogrammed: PB5 stays reset
         && (high & 0x40)    // DWEN unprogrammed: debugWIRE does not take over reset
         && !(high & 0x20);  // SPIEN programmed: ISP enabled
}
static_assert(keepsIsp(FUSE_HIGH), "fuses would lock out ISP");

}  // namespace attiny
