// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Minimal BMP280 driver (I2C, integer-only compensation, ATtiny-friendly)
#pragma once
#include <stdint.h>

namespace bmp280 {

// Last failed transfer: esp_err_t of the I2C driver (-1 = no acknowledge,
// 0x107 = timeout) and the register concerned. err = 0: transfers were fine.
struct Error {
  int err;
  uint8_t reg;
};

// Starts the I2C bus. idle() is called before every transfer and while
// waiting, so the caller can watch its deadlines (one transfer takes at most
// about 10 ms on a stuck bus).
void start(int sda, int scl, uint32_t clock, void (*idle)());

// Releases a stuck bus and restarts the I2C driver.
void restartBus();

// Probes 0x76 and 0x77 (a second time at once if neither answers), resets and configures the sensor:
// normal mode, osrs_t = x1, osrs_p = x1, IIR filter off, t_standby = 0.5 ms.
// Returns the found address or 0 if no sensor responded.
uint8_t begin();

// busy = conversion running (status bit 3). Returns false on I2C error.
bool measuring(bool& busy);

// Burst-reads T and P and returns the compensated pressure in Pa.
// Returns 0 on I2C error or if the sensor has no result yet.
uint32_t readPressurePa();

// Reads ctrl_meas and config as they are now. Returns false on I2C error.
bool readSetup(uint8_t& ctrlMeas, uint8_t& config);

// Error of the last transfer, and of the first attempt at 0x76 in the last begin().
Error lastError();
Error firstProbeError();

}  // namespace bmp280
