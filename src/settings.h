// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Bumper settings: both sets (lib/profiles) kept in RAM, stored in NVS
// (Preferences "bumper"). Changes come from the web server task only.
#pragma once
#include "bumper.h"
#include "profiles.h"

namespace settings {

// Loads from NVS; missing or invalid values -> defaults.
void begin();

// Both sets and which one is active
profiles::Profiles all();

// Values of the active set
bumper::Config get();

// Effective immediately if the active set is concerned, and stored.
profiles::Result saveOwn(const bumper::Config& c);
profiles::Result saveLearned(uint16_t thresholdPa);
profiles::Result copyLearnedToOwn();
profiles::Result activate(profiles::Id id);

// Measurement loop: true once after every change.
bool changed();

}  // namespace settings
