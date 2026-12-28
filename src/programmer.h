// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Programming socket for the ATtiny85/45 (lib/isp): pins, background task on
// core 0 and the status for the web interface. Wiring: docs/Verdrahtung.md
#pragma once
#include "bumper.h"
#include "isp.h"
#include "profiles.h"

namespace programmer {

enum class Job : uint8_t { None, Check, Program };

struct Status {
  uint32_t seq;  // changes with every update
  Job job;       // running or last job, None = none since the start
  bool busy;
  isp::Status isp;
  profiles::Id set;    // Program: set of values the user chose
  bumper::Config cfg;  // Program: its values, written to the EEPROM
};

// Switches all socket lines off.
void begin();

// Both return false if a job is still running (or could not be started).
bool startCheck();
bool startProgram(profiles::Id set, const bumper::Config& cfg);

bool busy();
Status status();

const char* firmwareVersion();
uint16_t firmwareSize(isp::Chip chip);

}  // namespace programmer
