// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for the bumper logic: pio test -e native
#include <unity.h>

#include "bumper.h"

using bumper::Logic;
using bumper::State;

static const bumper::Config CFG = {100, 200, 10};
static const uint32_t P0 = 100000;
static const uint32_t DT = 6;  // ms per measurement, about 170/s

static Logic logic;
static uint32_t now;

// Feeds a constant pressure for the given time.
static State feed(uint32_t pa, uint32_t ms) {
  State s = logic.state();
  for (uint32_t t = 0; t < ms; t += DT) {
    now += DT;
    logic.update(pa, now);
    s = logic.tick(now);
  }
  return s;
}

static void assertState(State want, State got) { TEST_ASSERT_EQUAL_UINT8((uint8_t)want, (uint8_t)got); }

void setUp() {
  now = 0xFFFFFF00u;  // millis() overflow happens during the tests
  logic.begin(CFG, now);
  assertState(State::Triggered, logic.state());  // no zero point yet
  assertState(State::Free, feed(P0, 300));
  TEST_ASSERT_EQUAL_UINT32(P0, logic.zeroPa());
}
void tearDown() {}

static void test_triggered_until_first_zero() {
  logic.begin(CFG, now);
  for (int i = 1; i < bumper::ZERO_SAMPLES; i++) assertState(State::Triggered, logic.update(P0, now += DT));
  TEST_ASSERT_EQUAL_UINT32(0, logic.zeroPa());
  assertState(State::Free, logic.update(P0, now += DT));
}

static void test_press_and_release() {
  assertState(State::Free, logic.update(P0 + 99, now += DT));
  assertState(State::Triggered, logic.update(P0 + 100, now += DT));
  // stays triggered as long as pressed, zero point frozen
  assertState(State::Triggered, feed(P0 + 500, 60000));
  TEST_ASSERT_EQUAL_UINT32(P0, logic.zeroPa());
  // hysteresis: released only below half the threshold
  assertState(State::Triggered, feed(P0 + 51, 1000));
  assertState(State::Free, logic.update(P0 + 49, now += DT));
}

static void test_hold_time() {
  uint32_t t0 = now += DT;
  assertState(State::Triggered, logic.update(P0 + 300, t0));
  assertState(State::Triggered, logic.update(P0, t0 + 6));
  assertState(State::Triggered, logic.update(P0, t0 + 199));
  assertState(State::Free, logic.update(P0, t0 + 200));
}

static void test_slow_drift() {
  uint32_t p = P0;
  for (int i = 0; i < 300; i++) assertState(State::Free, feed(p += 2, 1000));  // +600 Pa in 5 min
  TEST_ASSERT_UINT32_WITHIN(30, p, logic.zeroPa());
  for (int i = 0; i < 600; i++) assertState(State::Free, feed(p -= 2, 1000));  // -1200 Pa
  TEST_ASSERT_UINT32_WITHIN(30, p, logic.zeroPa());
  assertState(State::Triggered, logic.update(p + 200, now += DT));  // still works
}

static void test_tracking_time_constant() {
  feed(P0 - 1000, 10000);  // one time constant: 63 % of the step
  TEST_ASSERT_UINT32_WITHIN(20, P0 - 632, logic.zeroPa());
}

static void test_sensor_error() {
  const uint32_t last = now;
  assertState(State::Free, feed(0, 48));
  assertState(State::Free, feed(250000, 48));
  assertState(State::Free, logic.tick(last + 100));
  assertState(State::SensorFault, logic.tick(last + 101));
  now = last + 101;
  assertState(State::SensorFault, feed(0, 1000));  // invalid values do not end it
  assertState(State::Free, logic.update(P0, now += DT));
  assertState(State::SensorFault, feed(0, 1000));
  assertState(State::Triggered, logic.update(P0 + 300, now += DT));  // pressed meanwhile
}

// Up to 100 ms without a valid value: state and zero point stay as they were.
static void test_short_dropout() {
  for (int i = 0; i < 1000; i++) {
    assertState(State::Free, feed(0, 90));
    assertState(State::Free, logic.update(P0, now += DT));
  }
  TEST_ASSERT_EQUAL_UINT32(P0, logic.zeroPa());

  assertState(State::Free, feed(0, 90));
  assertState(State::Triggered, logic.update(P0 + 300, now += DT));  // pressed meanwhile
  assertState(State::Triggered, feed(0, 90));                        // stays pressed
  assertState(State::Triggered, logic.update(P0 + 300, now += DT));
  assertState(State::Free, feed(P0, 300));
}

// First zero point: a short dropout does not restart the average, a long one does.
static void test_dropout_during_first_zero() {
  logic.begin(CFG, now);
  feed(P0, 16 * DT);
  assertState(State::Triggered, feed(0, 90));
  assertState(State::Free, feed(P0, 16 * DT));

  logic.begin(CFG, now);
  feed(P0 + 1000, 16 * DT);
  assertState(State::SensorFault, feed(0, 120));
  assertState(State::Triggered, feed(P0, 31 * DT));
  assertState(State::Free, feed(P0, DT));
  TEST_ASSERT_EQUAL_UINT32(P0, logic.zeroPa());
}

// Sensor unplugged: every later call reports the fault, checked every ms.
static void test_unplugged() {
  const uint32_t last = now;
  for (uint32_t ms = 1; ms <= 1000; ms++) {
    logic.update(0, last + ms);
    assertState(ms <= 100 ? State::Free : State::SensorFault, logic.tick(last + ms));
  }
}

static void test_sensor_silent() {
  assertState(State::Free, logic.tick(now + bumper::SENSOR_TIMEOUT_MS));
  assertState(State::SensorFault, logic.tick(now + bumper::SENSOR_TIMEOUT_MS + 1));
  assertState(State::SensorFault, logic.tick(now += 3600000));
  assertState(State::Free, logic.update(P0, now += DT));
}

static void test_sensor_missing_at_start() {
  logic.begin(CFG, now);
  assertState(State::Triggered, logic.tick(now));
  assertState(State::SensorFault, logic.tick(now += 1000));
  assertState(State::Triggered, logic.update(P0, now += DT));  // zero point first
  assertState(State::Free, feed(P0, 300));
}

static void test_reset_zero() {
  feed(P0 + 400, 1000);
  logic.resetZero();
  assertState(State::Triggered, logic.state());
  assertState(State::Free, feed(P0 + 400, 300));
  TEST_ASSERT_EQUAL_UINT32(P0 + 400, logic.zeroPa());
}

static void test_config_limits() {
  TEST_ASSERT_TRUE(bumper::valid(bumper::DEFAULTS));
  TEST_ASSERT_TRUE(bumper::valid(bumper::CONFIG_MIN));
  TEST_ASSERT_TRUE(bumper::valid(bumper::CONFIG_MAX));
  TEST_ASSERT_FALSE(bumper::valid({19, 200, 10}));
  TEST_ASSERT_FALSE(bumper::valid({100, 5001, 10}));
  TEST_ASSERT_FALSE(bumper::valid({100, 200, 4}));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_triggered_until_first_zero);
  RUN_TEST(test_press_and_release);
  RUN_TEST(test_hold_time);
  RUN_TEST(test_slow_drift);
  RUN_TEST(test_tracking_time_constant);
  RUN_TEST(test_sensor_error);
  RUN_TEST(test_short_dropout);
  RUN_TEST(test_dropout_during_first_zero);
  RUN_TEST(test_unplugged);
  RUN_TEST(test_sensor_silent);
  RUN_TEST(test_sensor_missing_at_start);
  RUN_TEST(test_reset_zero);
  RUN_TEST(test_config_limits);
  return UNITY_END();
}
