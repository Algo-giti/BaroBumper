// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for the ATtiny EEPROM format and fuses: pio test -e native
#include <string.h>
#include <unity.h>

#include "attiny_config.h"
#include "attiny_fuses.h"

using attiny::CONFIG_LEN;

static const bumper::Config CFG = {0x0123, 0x0456, 0x0789};
static uint8_t raw[CONFIG_LEN];
static bumper::Config out;

void setUp() { attiny::encodeConfig(CFG, raw); }
void tearDown() {}

static void test_crc_check_value() {
  // Published: CRC-8/SMBUS (0x07, start 0) over "123456789" is 0xF4. Start 0xFF
  // is the same as start 0 with the first byte inverted.
  uint8_t msg[] = "123456789";
  msg[0] ^= 0xFF;
  TEST_ASSERT_EQUAL_HEX8(0xF4, attiny::crc8(msg, 9));
}

// Fixed bytes: a change of the layout must not go unnoticed.
static void test_layout() {
  const uint8_t want[CONFIG_LEN - 1] = {1, 0x23, 0x01, 0x56, 0x04, 0x89, 0x07};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(want, raw, CONFIG_LEN - 1);
  TEST_ASSERT_EQUAL_HEX8(attiny::crc8(want, CONFIG_LEN - 1), raw[CONFIG_LEN - 1]);
}

static void test_round_trip() {
  const bumper::Config all[] = {CFG, bumper::DEFAULTS, bumper::CONFIG_MIN, bumper::CONFIG_MAX};
  for (const bumper::Config& c : all) {
    attiny::encodeConfig(c, raw);
    TEST_ASSERT_TRUE(attiny::decodeConfig(raw, out));
    TEST_ASSERT_EQUAL_UINT16(c.thresholdPa, out.thresholdPa);
    TEST_ASSERT_EQUAL_UINT16(c.holdMs, out.holdMs);
    TEST_ASSERT_EQUAL_UINT16(c.trackS, out.trackS);
  }
}

static void test_empty_eeprom() {
  memset(raw, 0xFF, sizeof(raw));
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
  memset(raw, 0x00, sizeof(raw));
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
}

// Every single and double bit error is detected.
static void test_bit_errors() {
  const int bits = CONFIG_LEN * 8;
  for (int a = 0; a < bits; a++) {
    raw[a / 8] ^= 1 << (a % 8);
    TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
    for (int b = a + 1; b < bits; b++) {
      raw[b / 8] ^= 1 << (b % 8);
      TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
      raw[b / 8] ^= 1 << (b % 8);
    }
    raw[a / 8] ^= 1 << (a % 8);
  }
}

static void test_other_version() {
  raw[0] = attiny::CONFIG_VERSION + 1;
  raw[CONFIG_LEN - 1] = attiny::crc8(raw, CONFIG_LEN - 1);
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
}

static void test_values_out_of_range() {
  attiny::encodeConfig({19, 200, 10}, raw);
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
  attiny::encodeConfig({100, 5001, 10}, raw);
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
  attiny::encodeConfig({100, 200, 4}, raw);
  TEST_ASSERT_FALSE(attiny::decodeConfig(raw, out));
}

static void test_fuses_keep_isp() {
  TEST_ASSERT_TRUE(attiny::keepsIsp(attiny::FUSE_HIGH));
  TEST_ASSERT_FALSE(attiny::keepsIsp(attiny::FUSE_HIGH & ~0x80));  // reset pin off
  TEST_ASSERT_FALSE(attiny::keepsIsp(attiny::FUSE_HIGH & ~0x40));  // debugWIRE on
  TEST_ASSERT_FALSE(attiny::keepsIsp(attiny::FUSE_HIGH | 0x20));   // ISP off
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_crc_check_value);
  RUN_TEST(test_layout);
  RUN_TEST(test_round_trip);
  RUN_TEST(test_empty_eeprom);
  RUN_TEST(test_bit_errors);
  RUN_TEST(test_other_version);
  RUN_TEST(test_values_out_of_range);
  RUN_TEST(test_fuses_keep_isp);
  return UNITY_END();
}
