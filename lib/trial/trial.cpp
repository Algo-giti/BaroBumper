// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "trial.h"

namespace trial {

using bumper::State;

void Trial::start(const bumper::Config& cfg, uint16_t pressStartPa, uint32_t nowMs) {
  st_ = {st_.seq + 1, true, false, cfg, 0, 0, 0};
  pressStart_ = pressStartPa;
  contact_ = nowMs;
  pressed_ = near_ = known_ = false;
}

void Trial::stop() {
  if (!st_.active) return;
  st_.active = false;
  st_.seq++;
}

void Trial::setThreshold(uint16_t pa) {
  if (!st_.active || pa == st_.cfg.thresholdPa) return;
  st_.cfg.thresholdPa = pa;
  st_.seq++;
}

void Trial::resetCount() {
  if (!st_.active) return;
  st_.triggers = st_.peakPa = 0;
  pressed_ = false;  // a press going on starts again
  st_.seq++;
}

void Trial::contact(uint32_t nowMs) { contact_ = nowMs; }

void Trial::update(uint32_t pa, uint32_t zeroPa, State s, uint32_t nowMs) {
  if (!st_.active) return;
  if (known_ && last_ == State::Free && s == State::Triggered) {
    st_.triggers++;
    st_.triggerMs = nowMs;
    st_.seq++;
  }
  last_ = s;
  known_ = true;

  if (!zeroPa) return;
  const uint32_t rise = pa > zeroPa ? pa - zeroPa : 0;
  if (!pressed_) {
    if (rise < pressStart_) return;
    pressed_ = true;
    near_ = false;
    st_.peakPa = 0;
  }
  if (rise > st_.peakPa) {
    st_.peakPa = rise;
    st_.seq++;
  }
  if (rise >= pressStart_ / 2) {
    near_ = false;
  } else if (!near_) {
    near_ = true;
    nearSince_ = nowMs;
  } else if (nowMs - nearSince_ >= RELEASE_MS) {
    pressed_ = false;
  }
}

void Trial::tick(uint32_t nowMs) {
  if (!st_.active || nowMs - contact_ < CONTACT_MS) return;
  stop();
  st_.lost = true;
}

}  // namespace trial
