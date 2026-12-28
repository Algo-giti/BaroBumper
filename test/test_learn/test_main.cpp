// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for the learning: pio test -e native
#include <unity.h>

#include "bumper.h"
#include "learn.h"

using learn::Learn;
using learn::Phase;

static const uint32_t P0 = 100000;
static const uint32_t DT = 6;  // ms per measurement, about 170/s

static Learn l;
static uint32_t now;
static uint32_t base;    // pressure at rest
static uint32_t noise;   // simulated noise: base - noise .. base + noise
static uint32_t rnd;

static const learn::Status& st() { return l.status(); }

// Feeds base + extra (plus noise) for the given time.
static void feed(int32_t extra, uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += DT) {
    now += DT;
    rnd = rnd * 1103515245u + 12345u;
    const int32_t n = noise ? (int32_t)((rnd >> 16) % (2 * noise + 1)) - (int32_t)noise : 0;
    l.update((uint32_t)((int32_t)base + extra + n), now);
    l.tick(now);
  }
}

static void press(int32_t peak, uint32_t holdMs = 300) {
  feed(peak / 2, 30);
  feed(peak, holdMs);
  feed(peak / 2, 30);
  feed(0, 1000);
}

static void assertPhase(Phase want) { TEST_ASSERT_EQUAL_UINT8((uint8_t)want, (uint8_t)st().phase); }

// Starts and passes the rest phase.
static void ready(uint8_t count = 3) {
  l.start(count, now);
  assertPhase(Phase::Rest);
  feed(0, learn::REST_MS + DT);
  assertPhase(Phase::Wait);
}

void setUp() {
  now = 0xFFFFE000u;  // millis() overflow happens during the tests
  base = P0;
  noise = 8;
  rnd = 1;
  l = Learn();
}
void tearDown() {}

static void test_normal() {
  feed(0, 1000);
  assertPhase(Phase::Idle);
  ready();
  TEST_ASSERT_UINT32_WITHIN(1, P0, st().zeroPa);
  TEST_ASSERT_UINT32_WITHIN(1, 8, st().noisePa);
  press(400);
  TEST_ASSERT_EQUAL_UINT8(1, st().slot);
  assertPhase(Phase::Wait);
  TEST_ASSERT_FALSE(st().usable);  // only when all presses are recorded
  press(300);
  press(500);
  assertPhase(Phase::Done);
  TEST_ASSERT_UINT32_WITHIN(10, 400, st().peaks[0].pa);
  TEST_ASSERT_UINT32_WITHIN(10, 300, st().peaks[1].pa);
  TEST_ASSERT_UINT32_WITHIN(10, 500, st().peaks[2].pa);
  TEST_ASSERT_EQUAL_HEX8(0x07, st().selected);
  const uint32_t mean = (st().peaks[0].pa + st().peaks[1].pa + st().peaks[2].pa) / 3;
  TEST_ASSERT_EQUAL_UINT32(mean, st().meanPa);
  TEST_ASSERT_EQUAL_UINT16(mean / 2, st().thresholdPa);
  TEST_ASSERT_TRUE(st().usable);
  TEST_ASSERT_EQUAL_HEX8(0, st().missed);
  const learn::Status before = st();
  press(900);  // the result does not change any more
  feed(0, 2 * learn::WAIT_MS);
  TEST_ASSERT_EQUAL_UINT32(before.seq, st().seq);
}

static void test_peak_time() {
  noise = 0;
  ready();
  feed(200, 60);
  const uint32_t t = now + DT;
  feed(350, DT);
  feed(200, 60);
  TEST_ASSERT_EQUAL_UINT32(t, st().current.ms);
  TEST_ASSERT_EQUAL_UINT32(350, st().current.pa);
  TEST_ASSERT_EQUAL_UINT32(0, st().peaks[0].pa);  // not complete yet
  feed(0, 300);
  TEST_ASSERT_EQUAL_UINT32(t, st().peaks[0].ms);
  TEST_ASSERT_EQUAL_UINT32(350, st().peaks[0].pa);
}

// Records presses without noise, so that the values are exact.
template <uint8_t N>
static void record(const int32_t (&peaks)[N]) {
  noise = 0;
  ready(N);
  for (int32_t p : peaks) press(p);
  assertPhase(Phase::Done);
}

static void test_count() {
  for (uint8_t n = 1; n <= learn::PRESSES_MAX; n++) {
    ready(n);
    TEST_ASSERT_EQUAL_UINT8(n, st().count);
    for (uint8_t i = 0; i < n; i++) {
      assertPhase(Phase::Wait);
      TEST_ASSERT_EQUAL_UINT8(i, st().slot);
      press(200 + 10 * i);
    }
    assertPhase(Phase::Done);
    TEST_ASSERT_EQUAL_HEX8((1 << n) - 1, st().selected);
    TEST_ASSERT_TRUE(st().usable);
  }
  l.start(0, now);
  TEST_ASSERT_EQUAL_UINT8(1, st().count);
  l.start(255, now);
  TEST_ASSERT_EQUAL_UINT8(learn::PRESSES_MAX, st().count);
}

static void test_mean_and_threshold() {
  record({100, 200, 301});
  TEST_ASSERT_EQUAL_UINT32(200, st().meanPa);       // 200.3
  TEST_ASSERT_EQUAL_UINT16(100, st().thresholdPa);  // 50 %
  TEST_ASSERT_EQUAL_UINT16(40, st().minPa);         // 20 %
  TEST_ASSERT_EQUAL_UINT16(400, st().maxPa);        // 200 %
  l.setThreshold(66);
  TEST_ASSERT_EQUAL_UINT16(66, st().thresholdPa);
  l.setThreshold(39);
  TEST_ASSERT_EQUAL_UINT16(40, st().thresholdPa);
  l.setThreshold(5000);
  TEST_ASSERT_EQUAL_UINT16(400, st().thresholdPa);
  TEST_ASSERT_TRUE(st().usable);  // even if no press reaches it: a warning only
  TEST_ASSERT_EQUAL_HEX8(0x07, st().missed);
  record({200});
  TEST_ASSERT_EQUAL_UINT16(100, st().thresholdPa);  // a new recording starts at 50 % again
}

// A threshold set by the user is not moved by the selection, only limited.
static void test_threshold_stays_when_selection_changes() {
  record({100, 200, 600});
  l.setThreshold(220);
  l.select(2, false);  // mean 150
  TEST_ASSERT_EQUAL_UINT16(220, st().thresholdPa);
  l.select(1, false);  // mean 100: at most 200
  TEST_ASSERT_EQUAL_UINT16(200, st().thresholdPa);
  l.select(0, false);
  TEST_ASSERT_EQUAL_UINT16(0, st().thresholdPa);
  l.setThreshold(100);  // without a press there is no range
  l.select(1, true);
  TEST_ASSERT_EQUAL_UINT16(220, st().thresholdPa);
}

static void test_select() {
  record({100, 200, 600});
  TEST_ASSERT_EQUAL_UINT32(300, st().meanPa);
  l.select(2, false);
  TEST_ASSERT_EQUAL_HEX8(0x03, st().selected);
  TEST_ASSERT_EQUAL_UINT32(150, st().meanPa);
  TEST_ASSERT_EQUAL_UINT16(75, st().thresholdPa);
  TEST_ASSERT_EQUAL_UINT32(600, st().peaks[2].pa);  // still there
  l.select(0, false);
  l.select(1, false);
  TEST_ASSERT_EQUAL_UINT16(0, st().thresholdPa);
  TEST_ASSERT_FALSE(st().usable);
  l.select(2, true);
  TEST_ASSERT_EQUAL_UINT16(300, st().thresholdPa);
  TEST_ASSERT_TRUE(st().usable);
  l.select(3, true);  // not recorded in this run
  TEST_ASSERT_EQUAL_HEX8(0x04, st().selected);
}

static void test_missed() {
  record({100, 200, 600});
  TEST_ASSERT_EQUAL_UINT16(150, st().thresholdPa);
  TEST_ASSERT_EQUAL_HEX8(0x01, st().missed);
  TEST_ASSERT_TRUE(st().usable);  // a warning only
  l.select(0, false);  // the others are reported as well
  TEST_ASSERT_EQUAL_UINT16(200, st().thresholdPa);
  TEST_ASSERT_EQUAL_HEX8(0x01, st().missed);  // press 2 is equal: enough to trigger
  l.setThreshold(201);
  TEST_ASSERT_EQUAL_HEX8(0x03, st().missed);
  l.remove(0);  // but not deleted ones
  TEST_ASSERT_EQUAL_HEX8(0x02, st().missed);
}

// The warning agrees with the bumper logic: same presses, threshold in use.
static void test_missed_agrees_with_bumper_logic() {
  const int32_t peaks[] = {100, 149, 150, 151, 200};
  record(peaks);
  TEST_ASSERT_EQUAL_UINT32(150, st().meanPa);
  l.setThreshold(150);
  bumper::Logic logic;
  bumper::Config c = bumper::DEFAULTS;
  c.thresholdPa = st().thresholdPa;
  logic.begin(c, now);
  for (int i = 0; i < 40; i++) logic.update(P0, now += DT);
  for (int i = 0; i < 5; i++) {
    const bool triggered = logic.update(P0 + (uint32_t)peaks[i], now += DT) == bumper::State::Triggered;
    TEST_ASSERT_EQUAL(!(st().missed >> i & 1), triggered);
    logic.update(P0, now += c.holdMs + DT);
  }
}

// Never closer to the noise than floorPa, however weak the presses are.
static void test_distance_to_noise() {
  ready();
  const uint16_t floor = st().floorPa;
  TEST_ASSERT_EQUAL_UINT16(st().noisePa * learn::NOISE_FACTOR, floor);
  noise = 0;
  for (int i = 0; i < 3; i++) press(2 * floor - 4);
  assertPhase(Phase::Done);
  TEST_ASSERT_EQUAL_UINT16(floor, st().minPa);
  TEST_ASSERT_EQUAL_UINT16(floor, st().thresholdPa);  // 50 % would be less
  l.setThreshold(20);
  TEST_ASSERT_EQUAL_UINT16(floor, st().thresholdPa);
  TEST_ASSERT_TRUE(st().usable);
}

static void test_lowest_threshold() {
  record({learn::PRESS_MIN_PA});  // weakest press possible: exactly one value left
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MIN.thresholdPa, st().floorPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MIN.thresholdPa, st().minPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MIN.thresholdPa, st().maxPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MIN.thresholdPa, st().thresholdPa);
}

static void test_highest_threshold() {
  record({3000});
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MAX.thresholdPa, st().maxPa);  // not 6000
  record({100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000});
  TEST_ASSERT_EQUAL_UINT32(100000, st().meanPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MAX.thresholdPa, st().minPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MAX.thresholdPa, st().maxPa);
  TEST_ASSERT_EQUAL_UINT16(bumper::CONFIG_MAX.thresholdPa, st().thresholdPa);
  TEST_ASSERT_TRUE(st().usable);
}

static void test_remove() {
  record({100, 200, 600});
  l.remove(2);
  TEST_ASSERT_EQUAL_UINT32(0, st().peaks[2].pa);
  TEST_ASSERT_EQUAL_HEX8(0x03, st().selected);
  TEST_ASSERT_EQUAL_UINT32(150, st().meanPa);
  l.select(2, true);  // nothing to select any more
  TEST_ASSERT_EQUAL_HEX8(0x03, st().selected);
  l.remove(0);
  l.remove(1);
  TEST_ASSERT_FALSE(st().usable);
  assertPhase(Phase::Done);
}

static void test_again() {
  record({100, 200, 600});
  l.select(1, false);
  l.setThreshold(80);
  base += 500;  // changed in the meantime: a new zero point is taken
  l.again(2, now);
  assertPhase(Phase::Rest);
  TEST_ASSERT_TRUE(st().again);
  TEST_ASSERT_FALSE(st().usable);
  feed(0, learn::REST_AGAIN_MS + DT);
  assertPhase(Phase::Wait);
  TEST_ASSERT_EQUAL_UINT32(600, st().peaks[2].pa);  // kept until the new one is complete
  press(300);
  assertPhase(Phase::Done);  // only this one, not the following ones
  TEST_ASSERT_FALSE(st().again);
  TEST_ASSERT_EQUAL_UINT32(100, st().peaks[0].pa);
  TEST_ASSERT_EQUAL_UINT32(300, st().peaks[2].pa);
  TEST_ASSERT_EQUAL_HEX8(0x05, st().selected);
  TEST_ASSERT_EQUAL_UINT32(200, st().meanPa);
  TEST_ASSERT_EQUAL_UINT16(80, st().thresholdPa);

  l.remove(0);  // deleted ones too
  l.again(0, now);
  feed(0, learn::REST_AGAIN_MS + DT);
  press(150);
  TEST_ASSERT_EQUAL_UINT32(150, st().peaks[0].pa);
  TEST_ASSERT_EQUAL_HEX8(0x05, st().selected);
}

// Whatever goes wrong while recording again, the presses stay.
static void test_again_aborted() {
  record({100, 200, 600});
  const Phase reasons[] = {Phase::Idle, Phase::Restless, Phase::Timeout, Phase::SensorFault};
  for (Phase reason : reasons) {
    l.again(1, now);
    TEST_ASSERT_EQUAL_UINT8((uint8_t)Phase::Idle, (uint8_t)st().failed);
    if (reason == Phase::Restless) feed(200, 500);
    feed(0, learn::REST_AGAIN_MS + DT);
    if (reason == Phase::Idle) l.cancel(now);
    if (reason == Phase::Timeout) feed(0, learn::WAIT_MS);
    if (reason == Phase::SensorFault) l.tick(now + bumper::SENSOR_TIMEOUT_MS + 1);
    assertPhase(Phase::Done);
    TEST_ASSERT_EQUAL_UINT8((uint8_t)reason, (uint8_t)st().failed);
    TEST_ASSERT_FALSE(st().again);
    TEST_ASSERT_EQUAL_UINT32(200, st().peaks[1].pa);
    TEST_ASSERT_EQUAL_HEX8(0x07, st().selected);
    TEST_ASSERT_TRUE(st().usable);
  }
  l.cancel(now);
  assertPhase(Phase::Idle);
}

static void test_changes_only_when_done() {
  ready();
  press(300);
  const uint32_t seq = st().seq;
  l.select(0, false);
  l.remove(0);
  l.again(0, now);
  l.setThreshold(80);
  TEST_ASSERT_EQUAL_UINT32(seq, st().seq);
  TEST_ASSERT_EQUAL_HEX8(0x01, st().selected);
  press(300);
  press(300);
  l.remove(3);  // no such press
  l.again(3, now);
  assertPhase(Phase::Done);
  TEST_ASSERT_EQUAL_HEX8(0x07, st().selected);
}

static void test_restless() {
  l.start(3, now);
  feed(0, 2000);
  feed(200, 300);  // touched
  feed(0, learn::REST_MS);
  assertPhase(Phase::Restless);
  TEST_ASSERT_GREATER_THAN_UINT16(learn::NOISE_MAX_PA, st().noisePa);
  press(400);
  assertPhase(Phase::Restless);
  ready();  // repeating works
  for (int i = 0; i < 3; i++) press(400);
  assertPhase(Phase::Done);
}

static void test_long_hold_counts_once() {
  ready();
  press(400, 30000);
  TEST_ASSERT_EQUAL_UINT8(1, st().slot);
  assertPhase(Phase::Wait);
}

static void test_new_press_only_after_release() {
  ready();
  feed(400, 300);
  feed(100, 500);  // eased, but not back near the zero point
  feed(600, 300);
  feed(0, 100);  // back too briefly (bouncing)
  feed(300, 300);
  TEST_ASSERT_EQUAL_UINT8(0, st().slot);
  assertPhase(Phase::Press);
  feed(0, 300);
  TEST_ASSERT_EQUAL_UINT8(1, st().slot);
  TEST_ASSERT_UINT32_WITHIN(10, 600, st().peaks[0].pa);
}

static void test_slow_drift_is_no_press() {
  ready();
  for (int i = 0; i < 50; i++) {
    base += 1;  // 1 Pa/s: the zero point lags 10 Pa behind
    feed(0, 1000);
  }
  assertPhase(Phase::Wait);
  TEST_ASSERT_EQUAL_UINT8(0, st().slot);
  press(300);
  TEST_ASSERT_UINT32_WITHIN(20, 300, st().current.pa);
}

static void test_sensor_error() {
  l.start(3, now);
  const uint32_t t = now;
  l.update(0, t + 100);  // short dropout: ignored
  l.tick(t + 100);
  assertPhase(Phase::Rest);
  l.update(0, t + 101);
  l.tick(t + 101);
  assertPhase(Phase::SensorFault);
  ready();
  feed(400, 100);
  l.update(250000, now += DT);
  assertPhase(Phase::Press);
  TEST_ASSERT_UINT32_WITHIN(20, 400, st().current.pa);  // not taken as a peak
  l.tick(now += bumper::SENSOR_TIMEOUT_MS);
  assertPhase(Phase::SensorFault);
  feed(0, 1000);  // does not continue on its own
  assertPhase(Phase::SensorFault);
}

static void test_sensor_silent() {
  ready();
  l.tick(now + bumper::SENSOR_TIMEOUT_MS);
  assertPhase(Phase::Wait);
  l.tick(now + bumper::SENSOR_TIMEOUT_MS + 1);
  assertPhase(Phase::SensorFault);
}

static void test_timeout() {
  ready();
  feed(0, learn::WAIT_MS - 100);
  assertPhase(Phase::Wait);
  feed(0, 200);
  assertPhase(Phase::Timeout);

  ready();  // every press starts the time again
  feed(0, 40000);
  press(400);
  feed(0, 40000);
  assertPhase(Phase::Wait);
  feed(400, learn::WAIT_MS + 100);  // never released
  assertPhase(Phase::Timeout);
}

static void test_cancel() {
  l.start(3, now);
  feed(0, 1000);
  l.cancel(now);
  assertPhase(Phase::Idle);
  ready();
  feed(400, 100);
  l.cancel(now);
  assertPhase(Phase::Idle);
  press(400);
  assertPhase(Phase::Idle);
  TEST_ASSERT_EQUAL_UINT8(0, st().slot);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_normal);
  RUN_TEST(test_peak_time);
  RUN_TEST(test_count);
  RUN_TEST(test_mean_and_threshold);
  RUN_TEST(test_threshold_stays_when_selection_changes);
  RUN_TEST(test_select);
  RUN_TEST(test_missed);
  RUN_TEST(test_missed_agrees_with_bumper_logic);
  RUN_TEST(test_distance_to_noise);
  RUN_TEST(test_lowest_threshold);
  RUN_TEST(test_highest_threshold);
  RUN_TEST(test_remove);
  RUN_TEST(test_again);
  RUN_TEST(test_again_aborted);
  RUN_TEST(test_changes_only_when_done);
  RUN_TEST(test_restless);
  RUN_TEST(test_long_hold_counts_once);
  RUN_TEST(test_new_press_only_after_release);
  RUN_TEST(test_slow_drift_is_no_press);
  RUN_TEST(test_sensor_error);
  RUN_TEST(test_sensor_silent);
  RUN_TEST(test_timeout);
  RUN_TEST(test_cancel);
  return UNITY_END();
}
