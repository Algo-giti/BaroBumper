// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Connects the learning module (lib/learn) and the trial of its threshold
// (lib/trial) with both cores: they run in the measurement loop next to the
// bumper logic, the web only sends requests and reads a copy of the status.
#pragma once
#include "bumper.h"
#include "learn.h"
#include "trial.h"

namespace learning {

enum class Request : uint8_t {
  Start,      // arg = number of presses
  Cancel,     // also ends the trial
  Select,     // arg = press, from 0 (also for the next three)
  Deselect,
  Remove,
  Again,
  Threshold,  // arg = Pa
  TestStart,  // only with a usable threshold
  TestStop,
  TestReset,  // counter and last press, the trial goes on
  Contact,    // sign of life of a connected page
};

void begin();

// Web side. false: too many requests waiting, nothing happens.
bool request(Request r, uint16_t arg = 0);
learn::Status status();
trial::Status trialStatus();

// Values the bumper works with: those on trial, otherwise the active set.
bumper::Config config();

// Measurement loop
void update(uint32_t pa, uint32_t zeroPa, bumper::State s, uint32_t nowMs);  // every valid measurement
bool tick(uint32_t nowMs);  // every pass: requests, timeouts, publish status. true: config() has changed

}  // namespace learning
