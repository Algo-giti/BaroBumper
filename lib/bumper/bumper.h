// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Bumper logic: pressure in, state out. Integer-only, no Arduino/ESP32
// dependency, so the same code runs on the PC (tests) and on ATtiny45/85.
#pragma once
#include <stdint.h>

namespace bumper {

enum class State : uint8_t {
  Free = 0,
  Triggered = 1,    // pressed, hold time running or no zero point yet
  SensorFault = 2,  // no valid value for SENSOR_TIMEOUT_MS; counts as triggered for the output
};

struct Config {
  uint16_t thresholdPa;  // trigger at zero + threshold, release below half of it
  uint16_t holdMs;       // minimum time triggered
  uint16_t trackS;       // time constant of the zero point tracking
};

// VORLÄUFIG / PRELIMINARY: guessed values, no measurements on the real hose yet.
constexpr Config DEFAULTS = {100, 200, 10};

// Accepted range (lowest, highest value)
constexpr Config CONFIG_MIN = {20, 0, 5};
constexpr Config CONFIG_MAX = {5000, 5000, 3600};

constexpr uint32_t PA_MIN = 30000;           // outside of this: sensor error
constexpr uint32_t PA_MAX = 200000;          // a hard hit may exceed the 110 kPa sensor range
constexpr uint32_t SENSOR_TIMEOUT_MS = 100;  // no valid value for this long: sensor error
constexpr uint8_t ZERO_SAMPLES = 32;         // first zero point = mean of these

bool valid(const Config& c);
inline bool validPa(uint32_t pa) { return pa >= PA_MIN && pa <= PA_MAX; }

class Logic {
 public:
  void begin(const Config& c, uint32_t nowMs);
  void setConfig(const Config& c);  // c must be valid()

  // Forget the zero point and average a new one; triggered until it is ready.
  void resetZero();

  // Call for every new measurement. Values out of range (0 = read error) are
  // ignored: short dropouts keep state and zero point, longer ones: tick().
  State update(uint32_t pa, uint32_t nowMs);

  // Call regularly, also without valid measurements: reports SensorFault after
  // SENSOR_TIMEOUT_MS. The next valid value ends it.
  State tick(uint32_t nowMs);

  State state() const;
  uint32_t zeroPa() const;  // 0 = no zero point yet

 private:
  void setFault();

  Config cfg_ = DEFAULTS;
  uint32_t trackStepMs_ = 0;
  int32_t zero_ = 0;  // Pa * 4096
  uint32_t zeroSum_ = 0;
  uint8_t zeroCount_ = 0;
  bool pressed_ = false;
  bool fault_ = false;
  uint32_t pressedAt_ = 0;
  uint32_t lastValid_ = 0;
  uint32_t lastTrack_ = 0;
};

}  // namespace bumper
