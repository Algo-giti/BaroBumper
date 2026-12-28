// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "bmp280_calc.h"

namespace bmp280 {

namespace {

uint16_t u16le(const uint8_t* b) { return (uint16_t)b[0] | ((uint16_t)b[1] << 8); }

int32_t adc20(const uint8_t* b) {
  return ((int32_t)b[0] << 12) | ((int32_t)b[1] << 4) | (b[2] >> 4);
}

// Datasheet BST-BMP280-DS001, 8.2: 32-bit fixed-point compensation.
int32_t tFine(int32_t adcT, const Calib& c) {
  int32_t var1 = ((((adcT >> 3) - ((int32_t)c.T1 << 1))) * ((int32_t)c.T2)) >> 11;
  int32_t var2 = (((((adcT >> 4) - ((int32_t)c.T1)) * ((adcT >> 4) - ((int32_t)c.T1))) >> 12) *
                  ((int32_t)c.T3)) >> 14;
  return var1 + var2;
}

uint32_t compensateP(int32_t adcP, int32_t tf, const Calib& c) {
  int32_t var1 = (tf >> 1) - (int32_t)64000;
  int32_t var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)c.P6);
  var2 = var2 + ((var1 * ((int32_t)c.P5)) << 1);
  var2 = (var2 >> 2) + (((int32_t)c.P4) << 16);
  var1 = (((c.P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) + ((((int32_t)c.P2) * var1) >> 1)) >> 18;
  var1 = ((((32768 + var1)) * ((int32_t)c.P1)) >> 15);
  if (var1 == 0) return 0;
  uint32_t p = (((uint32_t)(((int32_t)1048576) - adcP) - (var2 >> 12))) * 3125;
  if (p < 0x80000000UL) {
    p = (p << 1) / ((uint32_t)var1);
  } else {
    p = (p / (uint32_t)var1) * 2;
  }
  var1 = (((int32_t)c.P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
  var2 = (((int32_t)(p >> 2)) * ((int32_t)c.P8)) >> 13;
  return (uint32_t)((int32_t)p + ((var1 + var2 + c.P7) >> 4));
}

}  // namespace

bool parseCalib(const uint8_t* raw, Calib& c) {
  c.T1 = u16le(raw + 0);
  c.T2 = (int16_t)u16le(raw + 2);
  c.T3 = (int16_t)u16le(raw + 4);
  c.P1 = u16le(raw + 6);
  c.P2 = (int16_t)u16le(raw + 8);
  c.P3 = (int16_t)u16le(raw + 10);
  c.P4 = (int16_t)u16le(raw + 12);
  c.P5 = (int16_t)u16le(raw + 14);
  c.P6 = (int16_t)u16le(raw + 16);
  c.P7 = (int16_t)u16le(raw + 18);
  c.P8 = (int16_t)u16le(raw + 20);
  c.P9 = (int16_t)u16le(raw + 22);
  return c.P1 != 0;
}

uint32_t pressurePa(const uint8_t* raw, const Calib& c) {
  const int32_t adcP = adc20(raw);
  const int32_t adcT = adc20(raw + 3);
  // 0x80000 = register reset value, no conversion done since power-up/reset
  if (adcP == 0x80000 || adcT == 0x80000) return 0;
  return compensateP(adcP, tFine(adcT, c), c);
}

}  // namespace bmp280
