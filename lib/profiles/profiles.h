// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Two sets of bumper settings, "Gelernt" (learned) and "Eigene" (entered by
// hand), and which of them is active. Learning only changes the learned set,
// everything entered by hand only the own set.
// No Arduino/ESP32 dependency (PC tests: pio test -e native).
//
// Storage keys: thr, hold, track      own set. Older versions kept their only
//                                     set here, so an update turns it into the
//                                     own set without any conversion.
//               l_thr, l_hold, l_track  learned set, missing = nothing learned
//               active                0 = own (also if missing), 1 = learned
// The flag "learned" of older versions is ignored: it also stayed set after
// changes by hand and does not prove where the values came from.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "bumper.h"

namespace profiles {

enum class Id : uint8_t { Own = 0, Learned = 1 };

// NVS on the ESP32, a fake in the tests
class Store {
 public:
  virtual bool get(const char* key, uint16_t& value) = 0;  // false: key does not exist
  virtual bool put(const char* key, uint16_t value) = 0;   // false: storing failed
};

struct Profiles {
  bumper::Config own = bumper::DEFAULTS;
  bumper::Config learned = bumper::DEFAULTS;
  bool hasLearned = false;  // false: learned is unusable and never active
  Id active = Id::Own;

  const bumper::Config& set(Id id) const { return id == Id::Learned ? learned : own; }
  const bumper::Config& current() const { return set(active); }
};

enum class Result : uint8_t {
  Ok,
  NotStored,   // changed until the next restart, storing failed
  NotLearned,  // nothing changed: there is no learned set
  Invalid,     // nothing changed: value out of range
};

// Missing or invalid values: own set = defaults, no learned set, own set active.
Profiles load(Store& store);

Result saveOwn(Profiles& p, Store& store, const bumper::Config& c);

// Learning only finds the threshold. Hold and tracking time of the learned set
// stay, the first time they are the defaults.
Result saveLearned(Profiles& p, Store& store, uint16_t thresholdPa);

Result copyLearnedToOwn(Profiles& p, Store& store);
Result activate(Profiles& p, Store& store, Id id);

// Texts "own" and "learned" of the web interface. false: anything else or nullptr.
bool parseId(const char* text, Id& id);

// Whole number from min to max: digits only, no sign, spaces or decimals.
// false: anything else or nullptr, out stays unchanged.
bool parseNumber(const char* text, uint16_t min, uint16_t max, uint16_t& out);

// Checks the three values as entered (nullptr = missing): digits only and in
// range. Otherwise false and a message for the user (UTF-8, German or English) in error.
bool parseConfig(const char* threshold, const char* hold, const char* track, bumper::Config& c,
                 char* error, size_t errorSize, bool german);

}  // namespace profiles
