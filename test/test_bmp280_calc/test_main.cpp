// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for the BMP280 compensation: pio test -e native
#include <unity.h>

#include "bmp280_calc.h"
#include "bumper.h"

// Calibration of the calculation example in the datasheet (BST-BMP280-DS001, 3.12)
static const int32_t EXAMPLE[12] = {27504, 26435, -1000, 36477, -10685, 3024,
                                    2855,  140,   -7,    15500, -14600, 6000};
static bmp280::Calib calib;

void setUp() {
  uint8_t raw[bmp280::CALIB_LEN];
  for (int i = 0; i < 12; i++) {
    raw[2 * i] = (uint8_t)EXAMPLE[i];
    raw[2 * i + 1] = (uint8_t)(EXAMPLE[i] >> 8);
  }
  TEST_ASSERT_TRUE(bmp280::parseCalib(raw, calib));
}
void tearDown() {}

static uint32_t pressure(uint32_t adcP, uint32_t adcT) {
  const uint8_t raw[bmp280::DATA_LEN] = {
      (uint8_t)(adcP >> 12), (uint8_t)(adcP >> 4), (uint8_t)(adcP << 4),
      (uint8_t)(adcT >> 12), (uint8_t)(adcT >> 4), (uint8_t)(adcT << 4)};
  return bmp280::pressurePa(raw, calib);
}

static void test_datasheet_example() {
  // Datasheet: 100653.27 Pa; the 32-bit version is a few Pa less accurate.
  TEST_ASSERT_UINT32_WITHIN(5, 100653, pressure(415148, 519888));
}

static void test_no_result_yet() {
  TEST_ASSERT_EQUAL_UINT32(0, pressure(0x80000, 519888));
  TEST_ASSERT_EQUAL_UINT32(0, pressure(415148, 0x80000));
  TEST_ASSERT_EQUAL_UINT32(0, pressure(0x80000, 0x80000));
  TEST_ASSERT_FALSE(bumper::validPa(0));  // and 0 is never taken as a pressure
}

static void test_check_setup() {
  using bmp280::Setup;
  TEST_ASSERT_TRUE(bmp280::checkSetup(0x27, 0x00) == Setup::Ours);
  TEST_ASSERT_TRUE(bmp280::checkSetup(0x00, 0x00) == Setup::Reset);
  TEST_ASSERT_TRUE(bmp280::checkSetup(0xFF, 0xFF) == Setup::Unknown);
  TEST_ASSERT_TRUE(bmp280::checkSetup(0x27, 0x10) == Setup::Unknown);
}

static void test_calibration_missing() {
  const uint8_t zero[bmp280::CALIB_LEN] = {};
  bmp280::Calib c;
  TEST_ASSERT_FALSE(bmp280::parseCalib(zero, c));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_datasheet_example);
  RUN_TEST(test_no_result_yet);
  RUN_TEST(test_check_setup);
  RUN_TEST(test_calibration_missing);
  return UNITY_END();
}
