// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings.h"

#include <Arduino.h>
#include <Preferences.h>

#include <atomic>

using profiles::Profiles;
using profiles::Result;

namespace {

constexpr const char* NVS_NS = "bumper";

class NvsStore : public profiles::Store {
 public:
  explicit NvsStore(bool readOnly) : open_(prefs_.begin(NVS_NS, readOnly)) {}
  ~NvsStore() {
    if (open_) prefs_.end();
  }
  bool get(const char* key, uint16_t& value) override {
    if (!open_ || !prefs_.isKey(key)) return false;
    value = prefs_.getUShort(key, value);
    return true;
  }
  bool put(const char* key, uint16_t value) override { return open_ && prefs_.putUShort(key, value); }

 private:
  Preferences prefs_;
  bool open_;
};

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;  // guards current (both cores)
Profiles current;
std::atomic<bool> dirty{false};

void publish(const Profiles& p) {
  portENTER_CRITICAL(&mux);
  current = p;
  portEXIT_CRITICAL(&mux);
}

// Works on a copy, because writing to the flash is not allowed inside the lock.
template <typename Change>
Result change(Change apply) {
  Profiles p = settings::all();
  NvsStore store(false);
  const Result r = apply(p, store);
  if (r == Result::Ok || r == Result::NotStored) {
    publish(p);
    dirty = true;
  }
  return r;
}

}  // namespace

namespace settings {

void begin() {
  NvsStore store(true);
  publish(profiles::load(store));
}

Profiles all() {
  portENTER_CRITICAL(&mux);
  Profiles p = current;
  portEXIT_CRITICAL(&mux);
  return p;
}

bumper::Config get() { return all().current(); }

Result saveOwn(const bumper::Config& c) {
  return change([&](Profiles& p, profiles::Store& s) { return profiles::saveOwn(p, s, c); });
}

Result saveLearned(uint16_t thresholdPa) {
  return change([&](Profiles& p, profiles::Store& s) { return profiles::saveLearned(p, s, thresholdPa); });
}

Result copyLearnedToOwn() {
  return change([](Profiles& p, profiles::Store& s) { return profiles::copyLearnedToOwn(p, s); });
}

Result activate(profiles::Id id) {
  return change([&](Profiles& p, profiles::Store& s) { return profiles::activate(p, s, id); });
}

bool changed() { return dirty.exchange(false); }

}  // namespace settings
