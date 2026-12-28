// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for programming the ATtiny against a simulated chip: pio test -e native
#include <string.h>
#include <unity.h>

#include <initializer_list>

#include "attiny_config.h"
#include "attiny_fuses.h"
#include "fake_chip.h"
#include "isp.h"

using isp::Chip;
using isp::Error;
using isp::Step;

static uint8_t fw85[5001], fw45[3492];  // 5001: odd, last page partly filled, beyond 4 KB
static uint8_t eeprom[attiny::CONFIG_LEN];
static isp::Image image;

void setUp() {
  for (unsigned i = 0; i < sizeof fw85; i++) fw85[i] = (uint8_t)(i * 7 + (i >> 8) + 2);
  for (unsigned i = 0; i < sizeof fw45; i++) fw45[i] = (uint8_t)(i * 5 + (i >> 8) + 4);
  attiny::encodeConfig({123, 456, 78}, eeprom);
  image = {{fw85, sizeof fw85}, {fw45, sizeof fw45}, eeprom, sizeof eeprom};
}
void tearDown() {}

// Holds after every run, good or bad.
static void assertClean(const FakeChip& c) {
  TEST_ASSERT_NULL_MESSAGE(c.violation, c.violation);
  TEST_ASSERT_TRUE_MESSAGE(c.isIdle(), "socket not idle");
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, c.lockWrites, "lock bits written");
  TEST_ASSERT_EQUAL_INT(0, c.unknownCommands);
  TEST_ASSERT_TRUE(c.reportsInOrder);
}

static isp::Status run(FakeChip& c, Error error, Step step) {
  const isp::Status s = isp::program(c, image);
  TEST_ASSERT_EQUAL_INT((int)error, (int)s.error);
  TEST_ASSERT_EQUAL_INT((int)step, (int)s.step);
  assertClean(c);
  return s;
}

static void assertProgrammed(const FakeChip& c, const uint8_t* fw, unsigned len) {
  TEST_ASSERT_EQUAL_HEX8_ARRAY(fw, c.flash, len);
  for (unsigned i = len; i < c.flashSize; i++) TEST_ASSERT_EQUAL_HEX8(0xFF, c.flash[i]);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(eeprom, c.eeprom, sizeof eeprom);
  TEST_ASSERT_EQUAL_HEX8(0xE2, c.low);
  TEST_ASSERT_EQUAL_HEX8(0xD5, c.high);
  TEST_ASSERT_EQUAL_HEX8(0xFF, c.ext);
}

static void makeTiny45(FakeChip& c) {
  c.signature[1] = 0x92;
  c.signature[2] = 0x06;
  c.flashSize = 4096;
}

static void test_tiny85() {
  FakeChip c;
  const isp::Status s = run(c, Error::None, Step::FunctionTest);
  TEST_ASSERT_EQUAL_INT((int)Chip::Tiny85, (int)s.chip);
  TEST_ASSERT_EQUAL_UINT8(100, s.percent);
  assertProgrammed(c, fw85, sizeof fw85);
}

static void test_tiny45() {
  FakeChip c;
  makeTiny45(c);
  const isp::Status s = run(c, Error::None, Step::FunctionTest);
  TEST_ASSERT_EQUAL_INT((int)Chip::Tiny45, (int)s.chip);
  assertProgrammed(c, fw45, sizeof fw45);
}

static void test_check_only_reads() {
  FakeChip c;
  const isp::Status s = isp::check(c);
  TEST_ASSERT_EQUAL_INT((int)Error::None, (int)s.error);
  TEST_ASSERT_EQUAL_INT((int)Chip::Tiny85, (int)s.chip);
  TEST_ASSERT_EQUAL_INT(0, c.writes());
  assertClean(c);
}

static void test_no_chip() {
  FakeChip c;
  c.present = false;
  run(c, Error::NoChip, Step::Connect);
  TEST_ASSERT_EQUAL_INT(0, c.writes());
}

static void test_rotated_chip() {
  FakeChip c;
  c.rotated = true;  // full supply would be a violation
  run(c, Error::Supply, Step::Connect);
  TEST_ASSERT_EQUAL_INT(0, c.writes());
}

static void test_wrong_chips() {
  const uint8_t others[][3] = {
      {0x1E, 0x91, 0x08},  // ATtiny25
      {0x1E, 0x90, 0x07},  // ATtiny13
      {0x1E, 0x93, 0x06},  // mixed bytes of both known chips
      {0x1F, 0x93, 0x0B},
  };
  for (const auto& sig : others) {
    FakeChip c;
    memcpy(c.signature, sig, 3);
    const isp::Status s = run(c, Error::WrongChip, Step::Connect);
    TEST_ASSERT_EQUAL_INT((int)Chip::None, (int)s.chip);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(sig, s.signature, 3);
    TEST_ASSERT_EQUAL_INT(0, c.writes());
  }
}

static void test_empty_signature_is_no_chip() {
  for (int v : {0x00, 0xFF}) {
    FakeChip c;
    memset(c.signature, v, 3);
    run(c, Error::NoChip, Step::Connect);
    TEST_ASSERT_EQUAL_INT(0, c.writes());
  }
}

static void test_enter_is_repeated() {
  FakeChip c;
  c.enterFailures = 3;
  run(c, Error::None, Step::FunctionTest);
  assertProgrammed(c, fw85, sizeof fw85);
}

// Fuses must stay untouched as long as anything before failed.
static void test_flash_error() {
  for (int addr : {0, 2000, 5000}) {
    FakeChip c;
    c.badFlashAddr = addr;
    fw85[addr] &= 0xFE;
    run(c, Error::Verify, Step::FlashVerify);
    TEST_ASSERT_EQUAL_INT(0, c.eepromWrites);
    TEST_ASSERT_EQUAL_INT(0, c.fuseWrites);
  }
}

static void test_eeprom_error() {
  FakeChip c;
  c.badEepromAddr = 2;
  TEST_ASSERT_EQUAL_HEX8(0, eeprom[2] & 1);
  run(c, Error::Verify, Step::EepromVerify);
  TEST_ASSERT_EQUAL_INT(0, c.fuseWrites);
}

static void test_fuse_error() {
  FakeChip c;
  c.fusesStuck = true;
  run(c, Error::Verify, Step::Fuses);
}

static void test_function_test() {
  FakeChip stuck, silent, hangs;
  stuck.outputStuckLow = true;
  run(stuck, Error::OutputLow, Step::FunctionTest);
  silent.firmwareSilent = true;
  run(silent, Error::OutputHigh, Step::FunctionTest);
  hangs.firmwareHangs = true;
  run(hangs, Error::OutputHigh, Step::FunctionTest);
}

// Same chip again: after an error and after success (EEPROM kept on erase, fuses already right).
static void test_program_again() {
  FakeChip c;
  c.badFlashAddr = 100;
  fw85[100] &= 0xFE;
  run(c, Error::Verify, Step::FlashVerify);
  c.badFlashAddr = -1;

  isp::program(c, image);
  assertProgrammed(c, fw85, sizeof fw85);
  const int fuseWrites = c.fuseWrites;

  attiny::encodeConfig({200, 300, 20}, eeprom);
  isp::program(c, image);
  assertProgrammed(c, fw85, sizeof fw85);
  TEST_ASSERT_EQUAL_INT(fuseWrites, c.fuseWrites);
  TEST_ASSERT_NULL(c.violation);
}

static void test_unused_extended_fuse_bits() {
  FakeChip c;
  c.ext = 0x01;  // only bit 0 exists
  run(c, Error::None, Step::FunctionTest);
  c.ext = 0xFE;
  const isp::Status s = isp::program(c, image);
  TEST_ASSERT_EQUAL_INT((int)Error::None, (int)s.error);
  TEST_ASSERT_EQUAL_HEX8(0xFF, c.ext);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tiny85);
  RUN_TEST(test_tiny45);
  RUN_TEST(test_check_only_reads);
  RUN_TEST(test_no_chip);
  RUN_TEST(test_rotated_chip);
  RUN_TEST(test_wrong_chips);
  RUN_TEST(test_empty_signature_is_no_chip);
  RUN_TEST(test_enter_is_repeated);
  RUN_TEST(test_flash_error);
  RUN_TEST(test_eeprom_error);
  RUN_TEST(test_fuse_error);
  RUN_TEST(test_function_test);
  RUN_TEST(test_program_again);
  RUN_TEST(test_unused_extended_fuse_bits);
  return UNITY_END();
}
