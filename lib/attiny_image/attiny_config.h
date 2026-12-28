// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Settings in the ATtiny EEPROM: read by the ATtiny firmware, written by the ESP32.
// Integer-only, no Arduino/AVR dependency (PC tests: pio test -e native).
//
//   Address  Content
//   0        format version (1)
//   1..2     threshold in Pa          (little endian)
//   3..4     hold time in ms          (little endian)
//   5..6     zero point tracking in s (little endian)
//   7        CRC-8 of bytes 0..6 (polynomial 0x07, start 0xFF)
//
// Erased (all 0xFF) and all-zero EEPROMs are invalid.
#pragma once
#include <stdint.h>

#include "bumper.h"

namespace attiny {

constexpr uint8_t CONFIG_ADDR = 0;     // EEPROM start address
constexpr uint8_t CONFIG_VERSION = 1;  // change with every change of the layout
constexpr uint8_t CONFIG_LEN = 8;

inline uint8_t crc8(const uint8_t* data, uint8_t len) {
  uint8_t crc = 0xFF;
  while (len--) {
    crc ^= *data++;
    for (uint8_t i = 0; i < 8; i++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
  }
  return crc;
}

inline void encodeConfig(const bumper::Config& c, uint8_t* raw) {
  raw[0] = CONFIG_VERSION;
  raw[1] = (uint8_t)c.thresholdPa;
  raw[2] = (uint8_t)(c.thresholdPa >> 8);
  raw[3] = (uint8_t)c.holdMs;
  raw[4] = (uint8_t)(c.holdMs >> 8);
  raw[5] = (uint8_t)c.trackS;
  raw[6] = (uint8_t)(c.trackS >> 8);
  raw[7] = crc8(raw, CONFIG_LEN - 1);
}

// Returns false if version, checksum or value range is wrong; c is then unusable.
inline bool decodeConfig(const uint8_t* raw, bumper::Config& c) {
  if (raw[0] != CONFIG_VERSION || raw[7] != crc8(raw, CONFIG_LEN - 1)) return false;
  c.thresholdPa = (uint16_t)(raw[1] | ((uint16_t)raw[2] << 8));
  c.holdMs = (uint16_t)(raw[3] | ((uint16_t)raw[4] << 8));
  c.trackS = (uint16_t)(raw[5] | ((uint16_t)raw[6] << 8));
  return bumper::valid(c);
}

}  // namespace attiny
