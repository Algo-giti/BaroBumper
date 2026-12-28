// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for trying out a threshold, together with the real bumper logic:
// pio test -e native
#include <unity.h>

#include "bumper.h"
#include "trial.h"

using bumper::Config;
using bumper::State;
using trial::Trial;

static const uint32_t P0 = 100000;
static const uint32_t DT = 6;  // ms per measurement
static const uint16_t PRESS_START = 24;
static const Config STORED = {300, 200, 10};
static const Config TRIAL = {100, 200, 10};

static bumper::Logic logic;
static Trial t;
static uint32_t now;

static const trial::Status& st() { return t.status(); }

static void feed(int32_t extra, uint32_t ms) {
  for (uint32_t i = 0; i < ms; i += DT) {
    now += DT;
    const uint32_t pa = (uint32_t)((int32_t)P0 + extra);
    const State s = logic.update(pa, now);
    t.update(pa, logic.zeroPa(), s, now);
    t.tick(now);
  }
}

static void press(int32_t peak) {
  feed(peak / 2, 30);
  feed(peak, 200);
  feed(peak / 2, 30);
  feed(0, 500);
}

static void start(const Config& c = TRIAL) {
  logic.setConfig(c);
  t.start(c, PRESS_START, now);
  const State s = logic.state();  // the state at the start comes with the next measurement
  t.update(P0, logic.zeroPa(), s, now += DT);
}

void setUp() {
  now = 0xFFFFE000u;  // millis() overflow happens during the tests
  logic = bumper::Logic();
  logic.begin(STORED, now);
  t = Trial();
  feed(0, 500);
}
void tearDown() {}

static void test_counts_and_peaks() {
  press(400);
  TEST_ASSERT_FALSE(st().active);
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);
  start();
  TEST_ASSERT_TRUE(st().active);
  TEST_ASSERT_EQUAL_UINT16(100, st().cfg.thresholdPa);
  press(150);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
  TEST_ASSERT_EQUAL_UINT32(150, st().peakPa);
  press(80);  // too weak to trigger, but its peak is shown
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
  TEST_ASSERT_UINT32_WITHIN(2, 80, st().peakPa);
  press(400);
  TEST_ASSERT_EQUAL_UINT32(2, st().triggers);
  TEST_ASSERT_UINT32_WITHIN(2, 400, st().peakPa);
  feed(PRESS_START - 1, 500);  // no press at all
  TEST_ASSERT_UINT32_WITHIN(2, 400, st().peakPa);
}

static void test_bouncing_is_one_press() {
  start();
  feed(200, 60);
  feed(0, 60);
  feed(50, 60);
  TEST_ASSERT_EQUAL_UINT32(200, st().peakPa);
  feed(0, 500);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
}

static void test_start_while_pressed() {
  feed(400, 100);
  start();
  feed(400, 100);
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);  // triggered before the trial
  feed(0, 500);
  press(400);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
}

static void test_sensor_fault_is_no_trigger() {
  start();
  feed(0, 100);
  now += bumper::SENSOR_TIMEOUT_MS + 1;
  TEST_ASSERT_EQUAL_UINT8((uint8_t)State::SensorFault, (uint8_t)logic.tick(now));
  feed(0, 100);
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);
}

static void test_threshold_changes_during_trial() {
  start();
  press(150);
  const uint32_t seq = st().seq;
  t.setThreshold(100);
  TEST_ASSERT_EQUAL_UINT32(seq, st().seq);
  t.setThreshold(200);
  TEST_ASSERT_NOT_EQUAL(seq, st().seq);
  TEST_ASSERT_EQUAL_UINT16(200, st().cfg.thresholdPa);
  TEST_ASSERT_EQUAL_UINT16(TRIAL.holdMs, st().cfg.holdMs);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);  // goes on counting
  logic.setConfig(st().cfg);
  press(150);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
  press(250);
  TEST_ASSERT_EQUAL_UINT32(2, st().triggers);
}

static void test_reset_count() {
  start();
  press(150);
  const uint32_t first = st().triggerMs;
  TEST_ASSERT_UINT32_WITHIN(800, now, first);
  t.resetCount();
  TEST_ASSERT_TRUE(st().active);
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);
  TEST_ASSERT_EQUAL_UINT32(0, st().peakPa);
  TEST_ASSERT_EQUAL_UINT16(100, st().cfg.thresholdPa);
  feed(3, 500);  // noise is no press
  TEST_ASSERT_EQUAL_UINT32(0, st().peakPa);
  press(250);
  TEST_ASSERT_EQUAL_UINT32(1, st().triggers);
  TEST_ASSERT_UINT32_WITHIN(2, 250, st().peakPa);
  TEST_ASSERT_GREATER_THAN_UINT32(0, st().triggerMs - first);

  feed(300, 100);  // reset while pressed: shown again, but no second trigger
  t.resetCount();
  feed(300, 100);
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);
  TEST_ASSERT_UINT32_WITHIN(2, 300, st().peakPa);
  feed(0, 60);
  t.resetCount();  // just released
  feed(3, 500);
  TEST_ASSERT_EQUAL_UINT32(0, st().peakPa);

  t.stop();
  const uint32_t seq = st().seq;
  t.resetCount();
  TEST_ASSERT_EQUAL_UINT32(seq, st().seq);
}

static void test_stop_and_restart() {
  start();
  press(150);
  t.stop();
  TEST_ASSERT_FALSE(st().active);
  TEST_ASSERT_FALSE(st().lost);
  const uint32_t seq = st().seq;
  t.stop();
  t.setThreshold(50);
  press(400);
  TEST_ASSERT_EQUAL_UINT32(seq, st().seq);
  TEST_ASSERT_EQUAL_UINT16(100, st().cfg.thresholdPa);
  start();
  TEST_ASSERT_EQUAL_UINT32(0, st().triggers);
  TEST_ASSERT_EQUAL_UINT32(0, st().peakPa);
}

static void test_ends_without_contact() {
  start();
  feed(0, trial::CONTACT_MS - 10 * DT);
  TEST_ASSERT_TRUE(st().active);
  t.contact(now);
  feed(0, trial::CONTACT_MS - 10 * DT);
  TEST_ASSERT_TRUE(st().active);
  t.tick(now += 20 * DT);  // also without measurements
  TEST_ASSERT_FALSE(st().active);
  TEST_ASSERT_TRUE(st().lost);
  t.contact(now);  // does not start it again
  t.tick(now);
  TEST_ASSERT_FALSE(st().active);
  start();
  TEST_ASSERT_FALSE(st().lost);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_counts_and_peaks);
  RUN_TEST(test_bouncing_is_one_press);
  RUN_TEST(test_start_while_pressed);
  RUN_TEST(test_sensor_fault_is_no_trigger);
  RUN_TEST(test_threshold_changes_during_trial);
  RUN_TEST(test_reset_count);
  RUN_TEST(test_stop_and_restart);
  RUN_TEST(test_ends_without_contact);
  return UNITY_END();
}
