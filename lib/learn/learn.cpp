// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "learn.h"

#include "bumper.h"  // limits only: valid pressure range, sensor timeout, threshold range

namespace learn {

namespace {
constexpr int32_t ONE_PA = 4096;         // fixed point as in the bumper logic
constexpr int32_t TRACK_DIV = 256;       // tracking: 1/256 of the difference per step
constexpr uint32_t TRACK_STEP_MS = 39;   // time constant 256 * 39 ms = 10 s

uint32_t larger(uint32_t a, uint32_t b) { return a > b ? a : b; }
uint32_t smaller(uint32_t a, uint32_t b) { return a < b ? a : b; }
}  // namespace

bool Learn::active() const {
  return st_.phase == Phase::Rest || st_.phase == Phase::Wait || st_.phase == Phase::Press;
}

void Learn::enter(Phase p, uint32_t nowMs) {
  st_.phase = p;
  st_.sinceMs = nowMs;
  st_.seq++;
  evaluate();
}

// A failed new recording of one press never costs the other ones.
void Learn::abort(Phase reason, uint32_t nowMs) {
  if (st_.again) {
    st_.again = false;
    st_.failed = reason;
    enter(Phase::Done, nowMs);
  } else {
    enter(reason, nowMs);
  }
}

void Learn::startRest(uint32_t nowMs) {
  count_ = 0;
  sum_ = 0;
  lastValid_ = nowMs;
  enter(Phase::Rest, nowMs);
}

void Learn::start(uint8_t count, uint32_t nowMs) {
  const uint32_t seq = st_.seq;
  st_ = {};
  st_.seq = seq;
  st_.count = (uint8_t)smaller(larger(count, 1), PRESSES_MAX);
  wanted_ = 0;
  startRest(nowMs);
}

void Learn::cancel(uint32_t nowMs) {
  if (active() && st_.again) {
    abort(Phase::Idle, nowMs);
    return;
  }
  const uint32_t seq = st_.seq;
  st_ = {};
  st_.seq = seq + 1;
}

void Learn::select(uint8_t press, bool on) {
  if (st_.phase != Phase::Done || press >= st_.count || !st_.peaks[press].pa) return;
  const uint8_t bit = (uint8_t)(1 << press);
  st_.selected = (uint8_t)(on ? st_.selected | bit : st_.selected & ~bit);
  st_.seq++;
  evaluate();
}

void Learn::remove(uint8_t press) {
  if (st_.phase != Phase::Done || press >= st_.count) return;
  st_.peaks[press] = {};
  st_.selected = (uint8_t)(st_.selected & ~(1 << press));
  st_.seq++;
  evaluate();
}

void Learn::again(uint8_t press, uint32_t nowMs) {
  if (st_.phase != Phase::Done || press >= st_.count) return;
  st_.slot = press;
  st_.again = true;
  st_.failed = Phase::Idle;
  startRest(nowMs);
}

void Learn::setThreshold(uint16_t pa) {
  if (st_.phase != Phase::Done || !st_.usable) return;
  wanted_ = (uint16_t)larger(smaller(pa, st_.maxPa), st_.minPa);
  st_.seq++;
  evaluate();
}

// Everything that follows from the selected presses and the threshold set.
// The range is never empty: every press reaches at least floorPa / 2.
void Learn::evaluate() {
  uint32_t sum = 0, n = 0;
  for (uint8_t i = 0; i < st_.count; i++) {
    if (!(st_.selected >> i & 1)) continue;
    sum += st_.peaks[i].pa;
    n++;
  }
  st_.meanPa = n ? sum / n : 0;
  st_.minPa = st_.maxPa = st_.thresholdPa = 0;
  if (n) {
    const uint32_t highest = bumper::CONFIG_MAX.thresholdPa;
    st_.minPa = (uint16_t)smaller(larger((st_.meanPa * PERCENT_MIN + 99) / 100, st_.floorPa), highest);
    st_.maxPa = (uint16_t)larger(smaller(st_.meanPa * PERCENT_MAX / 100, highest), st_.minPa);
    const uint32_t pa = wanted_ ? wanted_ : st_.meanPa * PERCENT_DEFAULT / 100;
    st_.thresholdPa = (uint16_t)larger(smaller(pa, st_.maxPa), st_.minPa);
  }
  st_.usable = st_.phase == Phase::Done && n;
  st_.missed = 0;
  for (uint8_t i = 0; i < st_.count; i++) {
    if (st_.peaks[i].pa && st_.peaks[i].pa < st_.thresholdPa) st_.missed |= (uint8_t)(1 << i);
  }
}

void Learn::update(uint32_t pa, uint32_t nowMs) {
  if (!active() || !bumper::validPa(pa)) return;  // short dropouts are ignored, see tick()
  lastValid_ = nowMs;
  if (st_.phase == Phase::Rest) {
    rest(pa, nowMs);
  } else if (st_.phase == Phase::Wait) {
    wait(pa, nowMs);
  } else {
    press(pa, nowMs);
  }
}

void Learn::tick(uint32_t nowMs) {
  if (!active()) return;
  if (nowMs - lastValid_ > bumper::SENSOR_TIMEOUT_MS) {
    abort(Phase::SensorFault, nowMs);
  } else if (st_.phase != Phase::Rest && nowMs - st_.sinceMs >= WAIT_MS) {
    abort(Phase::Timeout, nowMs);
  }
}

void Learn::rest(uint32_t pa, uint32_t nowMs) {
  if (count_ == 0) first_ = min_ = max_ = pa;
  min_ = smaller(min_, pa);
  max_ = larger(max_, pa);
  sum_ += (int32_t)pa - (int32_t)first_;
  count_++;
  if (nowMs - st_.sinceMs < (st_.again ? REST_AGAIN_MS : REST_MS)) return;

  const int32_t n = (int32_t)count_;
  zero_ = ((int32_t)first_ + sum_ / n) * ONE_PA + (sum_ % n) * ONE_PA / n;
  st_.zeroPa = (uint32_t)(zero_ + ONE_PA / 2) / ONE_PA;
  const uint32_t noise = larger(max_ - st_.zeroPa, st_.zeroPa - min_);
  if (!st_.again) st_.noisePa = (uint16_t)smaller(noise, UINT16_MAX);  // the long rest counts
  if (noise > NOISE_MAX_PA) {
    abort(Phase::Restless, nowMs);
    return;
  }
  if (!st_.again) {
    const uint32_t margin = noise * NOISE_FACTOR;
    st_.floorPa = (uint16_t)larger(margin, bumper::CONFIG_MIN.thresholdPa);
    pressStart_ = (int32_t)larger(margin, PRESS_MIN_PA);
  }
  lastTrack_ = nowMs;
  enter(Phase::Wait, nowMs);
}

void Learn::wait(uint32_t pa, uint32_t nowMs) {
  const int32_t diff = (int32_t)pa * ONE_PA - zero_;
  if (diff >= pressStart_ * ONE_PA) {
    st_.zeroPa = (uint32_t)(zero_ + ONE_PA / 2) / ONE_PA;
    st_.current = {nowMs, (uint32_t)(diff / ONE_PA)};
    near_ = false;
    enter(Phase::Press, nowMs);
  } else if (nowMs - lastTrack_ >= TRACK_STEP_MS) {
    zero_ += diff / TRACK_DIV;  // follow slow changes (warmth), frozen while pressed
    lastTrack_ = nowMs;
  }
}

void Learn::press(uint32_t pa, uint32_t nowMs) {
  const int32_t diff = (int32_t)pa * ONE_PA - zero_;
  Peak& peak = st_.current;
  if (diff >= (int32_t)(peak.pa + 1) * ONE_PA) {
    peak = {nowMs, (uint32_t)(diff / ONE_PA)};
    st_.seq++;
  }
  if (diff >= pressStart_ * (ONE_PA / 2)) {
    near_ = false;
    return;
  }
  if (!near_) {
    near_ = true;
    nearSince_ = nowMs;
  }
  if (nowMs - nearSince_ < RELEASE_MS) return;

  lastTrack_ = nowMs;
  st_.peaks[st_.slot] = peak;
  st_.selected |= (uint8_t)(1 << st_.slot);
  if (st_.again || st_.slot + 1 == st_.count) {
    st_.again = false;
    enter(Phase::Done, nowMs);
  } else {
    st_.slot++;
    enter(Phase::Wait, nowMs);
  }
}

}  // namespace learn
