// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Trying out a threshold before it is stored: holds the preliminary values,
// counts the triggers and ends on its own when the web page is gone.
// No Arduino/ESP32 dependency. Only listens: the bumper logic runs unchanged,
// the caller gives it either these values or the stored ones.
#pragma once
#include <stdint.h>

#include "bumper.h"

namespace trial {

constexpr uint32_t CONTACT_MS = 60000;  // no page connected for this long: stored values again
constexpr uint32_t RELEASE_MS = 200;    // near zero for this long = end of the press (no bouncing)

struct Status {
  uint32_t seq;        // changes with every change below
  bool active;
  bool lost;           // the last trial ended because no page was connected
  bumper::Config cfg;  // valid while active
  uint32_t triggers;
  uint32_t triggerMs;  // time of the last trigger, valid if triggers > 0
  uint32_t peakPa;     // last press, also if it did not trigger; 0 = none yet
};

class Trial {
 public:
  // cfg must be valid. A press begins pressStartPa above the zero point.
  void start(const bumper::Config& cfg, uint16_t pressStartPa, uint32_t nowMs);
  void stop();
  void setThreshold(uint16_t pa);
  void resetCount();  // triggers and last press, the trial goes on

  void contact(uint32_t nowMs);  // sign of life of a connected page

  // Call after the bumper logic for every valid measurement.
  void update(uint32_t pa, uint32_t zeroPa, bumper::State s, uint32_t nowMs);
  void tick(uint32_t nowMs);

  const Status& status() const { return st_; }

 private:
  Status st_ = {};
  uint32_t pressStart_ = 0;
  uint32_t contact_ = 0;
  uint32_t nearSince_ = 0;
  bool pressed_ = false;
  bool near_ = false;
  bool known_ = false;  // last_ is valid
  bumper::State last_ = bumper::State::Free;
};

}  // namespace trial
