// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "bumper.h"

namespace bumper {

namespace {
constexpr int32_t ONE_PA = 4096;    // fixed point; PA_MAX * 4096 fits into int32
constexpr int32_t TRACK_DIV = 256;  // tracking: 1/256 of the difference per step
}  // namespace

bool valid(const Config& c) {
  return c.thresholdPa >= CONFIG_MIN.thresholdPa && c.thresholdPa <= CONFIG_MAX.thresholdPa &&
         c.holdMs >= CONFIG_MIN.holdMs && c.holdMs <= CONFIG_MAX.holdMs &&
         c.trackS >= CONFIG_MIN.trackS && c.trackS <= CONFIG_MAX.trackS;
}

void Logic::begin(const Config& c, uint32_t nowMs) {
  setConfig(c);
  resetZero();
  fault_ = false;
  lastValid_ = nowMs;
}

void Logic::setConfig(const Config& c) {
  cfg_ = c;
  trackStepMs_ = (uint32_t)c.trackS * 1000 / TRACK_DIV;
}

void Logic::resetZero() {
  zeroCount_ = 0;
  zeroSum_ = 0;
  pressed_ = false;
}

void Logic::setFault() {
  fault_ = true;
  if (zeroCount_ < ZERO_SAMPLES) resetZero();  // no average across a long gap
}

State Logic::update(uint32_t pa, uint32_t nowMs) {
  if (!validPa(pa)) return state();
  const bool afterFault = fault_;
  fault_ = false;
  lastValid_ = nowMs;

  if (zeroCount_ < ZERO_SAMPLES) {
    zeroSum_ += pa;
    if (++zeroCount_ == ZERO_SAMPLES) {
      zero_ = (int32_t)(zeroSum_ * (uint32_t)(ONE_PA / ZERO_SAMPLES));
      lastTrack_ = nowMs;
    }
    return state();
  }

  const int32_t diff = (int32_t)pa * ONE_PA - zero_;
  const int32_t threshold = (int32_t)cfg_.thresholdPa * ONE_PA;
  if (!pressed_) {
    if (diff >= threshold) {
      pressed_ = true;
      pressedAt_ = nowMs;
    }
  } else if (diff < threshold / 2 && nowMs - pressedAt_ >= cfg_.holdMs) {
    pressed_ = false;
  }

  if (pressed_ || afterFault) {
    lastTrack_ = nowMs;  // zero point frozen
  } else if (nowMs - lastTrack_ >= trackStepMs_) {
    zero_ += diff / TRACK_DIV;
    lastTrack_ += trackStepMs_;
    if (nowMs - lastTrack_ >= trackStepMs_) lastTrack_ = nowMs;  // never catch up in a burst
  }
  return state();
}

State Logic::tick(uint32_t nowMs) {
  if (!fault_ && nowMs - lastValid_ > SENSOR_TIMEOUT_MS) setFault();
  return state();
}

State Logic::state() const {
  if (fault_) return State::SensorFault;
  if (pressed_ || zeroCount_ < ZERO_SAMPLES) return State::Triggered;
  return State::Free;
}

uint32_t Logic::zeroPa() const {
  return zeroCount_ < ZERO_SAMPLES ? 0 : (uint32_t)(zero_ + ONE_PA / 2) / ONE_PA;
}

}  // namespace bumper
