// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// BMP280 registers and pressure compensation, shared by ESP32 and ATtiny.
// 32-bit integers only, no bus access, no Arduino/ESP32 dependency.
#pragma once
#include <stdint.h>

namespace bmp280 {

constexpr uint8_t REG_CALIB = 0x88;
constexpr uint8_t REG_ID = 0xD0;
constexpr uint8_t REG_RESET = 0xE0;
constexpr uint8_t REG_STATUS = 0xF3;
constexpr uint8_t REG_CTRL_MEAS = 0xF4;
constexpr uint8_t REG_CONFIG = 0xF5;
constexpr uint8_t REG_DATA = 0xF7;  // press_msb .. temp_xlsb

constexpr uint8_t RESET_VALUE = 0xB6;
constexpr uint8_t STATUS_IM_UPDATE = 0x01;  // NVM copy running
constexpr uint8_t STATUS_MEASURING = 0x08;  // conversion running
constexpr uint8_t CONFIG_VALUE = 0x00;      // t_sb = 0.5 ms, filter off, no 3-wire SPI
constexpr uint8_t CTRL_MEAS_VALUE = 0x27;   // osrs_t x1, osrs_p x1, normal mode

constexpr uint8_t CTRL_MEAS_RESET = 0x00;   // values after power-up/reset (sleep mode)
constexpr uint8_t CONFIG_RESET = 0x00;      // same as CONFIG_VALUE: only ctrl_meas tells a restart

constexpr uint8_t STALL_MS = 30;  // no valid value for this long (normal: 6 ms): set up again
constexpr uint8_t RETRY_MS = 10;  // sensor not found: next attempt

constexpr uint8_t CALIB_LEN = 24;
constexpr uint8_t DATA_LEN = 6;

struct Calib {
  uint16_t T1;
  int16_t T2, T3;
  uint16_t P1;
  int16_t P2, P3, P4, P5, P6, P7, P8, P9;
};

// 0x58 = BMP280 (0x56/0x57 = samples), 0x60 = BME280 (T/P registers compatible)
inline bool knownId(uint8_t id) { return id == 0x58 || id == 0x56 || id == 0x57 || id == 0x60; }

// What the settings registers say after a dropout
enum class Setup : uint8_t {
  Ours,     // still configured: disturbance on the bus only
  Reset,    // reset values: the sensor has restarted
  Unknown,  // anything else
};
inline Setup checkSetup(uint8_t ctrlMeas, uint8_t config) {
  if (ctrlMeas == CTRL_MEAS_VALUE && config == CONFIG_VALUE) return Setup::Ours;
  if (ctrlMeas == CTRL_MEAS_RESET && config == CONFIG_RESET) return Setup::Reset;
  return Setup::Unknown;
}

// raw = CALIB_LEN bytes from REG_CALIB. Returns false if they are unusable.
bool parseCalib(const uint8_t* raw, Calib& c);

// raw = DATA_LEN bytes from REG_DATA. Returns Pa, 0 if the sensor has no result yet.
uint32_t pressurePa(const uint8_t* raw, const Calib& c);

}  // namespace bmp280
