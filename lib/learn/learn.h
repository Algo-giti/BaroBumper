// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Learning the threshold: measures zero point and noise at rest, then the
// peaks of 1 to 8 presses. The threshold is chosen in Pa around the mean of the
// selected presses, half of it by default. Integer-only, no Arduino/ESP32 dependency. Only
// listens: never touches the bumper logic, its output or the settings.
#pragma once
#include <stdint.h>

namespace learn {

enum class Phase : uint8_t {
  Idle = 0,
  Rest,         // hands off: zero point and noise are measured
  Wait,         // waiting for the next press
  Press,        // pressed, waiting for the release
  Done,         // all presses recorded: select, delete, record again
  Restless,     // aborted: too much noise at rest
  SensorFault,  // aborted: no valid values
  Timeout,      // aborted: no press or no release for WAIT_MS
};

constexpr uint8_t PRESSES_MAX = 8;
constexpr uint8_t PRESSES_DEFAULT = 3;
// Threshold in percent of the mean
constexpr uint8_t PERCENT_MIN = 20;
constexpr uint8_t PERCENT_MAX = 200;
constexpr uint8_t PERCENT_DEFAULT = 50;
constexpr uint32_t REST_MS = 5000;
constexpr uint32_t REST_AGAIN_MS = 1000;  // before recording a single press again: zero point only
constexpr uint32_t WAIT_MS = 60000;
constexpr uint32_t RELEASE_MS = 200;  // near zero for this long = released (no bouncing)

// VORLÄUFIG / PRELIMINARY: guessed values, no measurements on the real hose yet.
constexpr uint16_t NOISE_MAX_PA = 40;  // more than this at rest: restless
constexpr uint16_t NOISE_FACTOR = 3;   // threshold at least this many times the noise
constexpr uint16_t PRESS_MIN_PA = 10;  // smaller rises never count as a press

struct Peak {
  uint32_t ms;  // time of the highest value
  uint32_t pa;  // above the zero point, 0 = not recorded or deleted
};

struct Status {
  uint32_t seq;     // changes with every change below
  Phase phase;
  uint8_t count;    // presses wanted
  uint8_t slot;     // phases Rest to Press: the press being recorded, from 0
  bool again;       // phases Rest to Press: a single press is recorded again
  Phase failed;     // phase Done: why recording again was aborted, otherwise Idle
  uint8_t selected;  // bit n = press n counts
  uint8_t missed;    // bit n = recorded, but would not trigger at thresholdPa
  uint16_t noisePa;  // largest deviation from the zero point at rest (limited to 65535)
  uint16_t floorPa;  // lowest threshold with a clear distance to the noise
  uint16_t minPa;        // range for the threshold: percent of the mean, but never below
  uint16_t maxPa;        // floorPa or above the highest value allowed; 0 = no press selected
  uint16_t thresholdPa;  // within this range, 0 = no press selected
  bool usable;           // phase Done and at least one press selected
  uint32_t meanPa;       // of the selected presses
  uint32_t zeroPa;       // zero point at the end of the rest / start of the last press
  uint32_t sinceMs;      // start of the phase
  Peak current;          // phase Press: still growing
  Peak peaks[PRESSES_MAX];
};

class Learn {
 public:
  // Starts all over with count presses (limited to 1..PRESSES_MAX).
  void start(uint8_t count, uint32_t nowMs);

  // Back to Idle. While a press is recorded again: only stops that, the
  // recorded presses stay.
  void cancel(uint32_t nowMs);

  // Only in phase Done, otherwise (or with a wrong press) without effect.
  void select(uint8_t press, bool on);
  void remove(uint8_t press);
  void again(uint8_t press, uint32_t nowMs);  // the old value stays until the new one is complete
  // Limited to minPa..maxPa. Stays when the selection changes, as far as the
  // new range allows; until the first call the threshold follows the mean.
  void setThreshold(uint16_t pa);

  // Call for every new measurement. pa = 0 (or out of range) = sensor error.
  void update(uint32_t pa, uint32_t nowMs);

  // Call regularly, also without new measurements: silent sensor and timeout.
  void tick(uint32_t nowMs);

  bool active() const;
  const Status& status() const { return st_; }
  uint16_t pressStartPa() const { return (uint16_t)pressStart_; }  // a press begins here

 private:
  void enter(Phase p, uint32_t nowMs);
  void abort(Phase reason, uint32_t nowMs);
  void rest(uint32_t pa, uint32_t nowMs);
  void wait(uint32_t pa, uint32_t nowMs);
  void press(uint32_t pa, uint32_t nowMs);
  void startRest(uint32_t nowMs);
  void evaluate();

  Status st_ = {};
  uint16_t wanted_ = 0;    // threshold set by the user, 0 = not yet
  int32_t zero_ = 0;       // Pa * 4096
  int32_t pressStart_ = PRESS_MIN_PA;  // Pa above zero
  uint32_t first_ = 0;     // rest: first value, sum relative to it
  int32_t sum_ = 0;
  uint32_t count_ = 0;
  uint32_t min_ = 0;
  uint32_t max_ = 0;
  uint32_t lastValid_ = 0;
  uint32_t lastTrack_ = 0;
  uint32_t nearSince_ = 0;
  bool near_ = false;
};

}  // namespace learn
