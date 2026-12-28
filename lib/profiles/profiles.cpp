// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "profiles.h"

#include <stdio.h>
#include <string.h>

namespace profiles {

namespace {

struct Keys {
  const char *threshold, *hold, *track;
};
constexpr Keys OWN = {"thr", "hold", "track"};
constexpr Keys LEARNED = {"l_thr", "l_hold", "l_track"};
constexpr const char* ACTIVE = "active";

Result write(Store& store, const Keys& k, const bumper::Config& c) {
  const bool ok = store.put(k.threshold, c.thresholdPa) && store.put(k.hold, c.holdMs) &&
                  store.put(k.track, c.trackS);
  return ok ? Result::Ok : Result::NotStored;
}

}  // namespace

Profiles load(Store& store) {
  Profiles p;
  // A single missing value is replaced by its default, like in older versions.
  store.get(OWN.threshold, p.own.thresholdPa);
  store.get(OWN.hold, p.own.holdMs);
  store.get(OWN.track, p.own.trackS);
  if (!bumper::valid(p.own)) p.own = bumper::DEFAULTS;

  p.hasLearned = store.get(LEARNED.threshold, p.learned.thresholdPa) &&
                 store.get(LEARNED.hold, p.learned.holdMs) &&
                 store.get(LEARNED.track, p.learned.trackS) && bumper::valid(p.learned);
  if (!p.hasLearned) p.learned = bumper::DEFAULTS;

  uint16_t active = 0;
  if (p.hasLearned && store.get(ACTIVE, active) && active == (uint16_t)Id::Learned) p.active = Id::Learned;
  return p;
}

Result saveOwn(Profiles& p, Store& store, const bumper::Config& c) {
  if (!bumper::valid(c)) return Result::Invalid;
  p.own = c;
  return write(store, OWN, c);
}

Result saveLearned(Profiles& p, Store& store, uint16_t thresholdPa) {
  bumper::Config c = p.learned;
  c.thresholdPa = thresholdPa;
  if (!bumper::valid(c)) return Result::Invalid;
  p.learned = c;
  p.hasLearned = true;
  return write(store, LEARNED, c);
}

Result copyLearnedToOwn(Profiles& p, Store& store) {
  if (!p.hasLearned) return Result::NotLearned;
  return saveOwn(p, store, p.learned);
}

Result activate(Profiles& p, Store& store, Id id) {
  if (id == Id::Learned && !p.hasLearned) return Result::NotLearned;
  p.active = id;
  return store.put(ACTIVE, (uint16_t)id) ? Result::Ok : Result::NotStored;
}

bool parseId(const char* text, Id& id) {
  if (!text) return false;
  if (strcmp(text, "own") == 0) {
    id = Id::Own;
  } else if (strcmp(text, "learned") == 0) {
    id = Id::Learned;
  } else {
    return false;
  }
  return true;
}

bool parseNumber(const char* text, uint16_t min, uint16_t max, uint16_t& out) {
  uint32_t n = 0;
  if (!text || !*text) return false;
  for (; *text; text++) {
    if (*text < '0' || *text > '9') return false;
    n = n * 10 + (uint32_t)(*text - '0');
    if (n > max) return false;
  }
  if (n < min) return false;
  out = (uint16_t)n;
  return true;
}

bool parseConfig(const char* threshold, const char* hold, const char* track, bumper::Config& c,
                 char* error, size_t errorSize, bool german) {
  using bumper::CONFIG_MAX;
  using bumper::CONFIG_MIN;
  const struct {
    const char *name, *nameEn, *unit, *text;
    uint16_t min, max;
    uint16_t& out;
  } fields[] = {
      {"Schwelle", "Threshold", "Pa", threshold, CONFIG_MIN.thresholdPa, CONFIG_MAX.thresholdPa, c.thresholdPa},
      {"Haltezeit", "Hold time", "ms", hold, CONFIG_MIN.holdMs, CONFIG_MAX.holdMs, c.holdMs},
      {"Nachführzeit", "Tracking time", "s", track, CONFIG_MIN.trackS, CONFIG_MAX.trackS, c.trackS},
  };
  for (const auto& f : fields) {
    if (parseNumber(f.text, f.min, f.max, f.out)) continue;
    const bool missing = !f.text || !*f.text;
    if (german) {
      snprintf(error, errorSize, "%s %s: Erlaubt sind ganze Zahlen von %u bis %u %s. Nichts gespeichert.", f.name,
               missing ? "fehlt" : "ist unzulässig", (unsigned)f.min, (unsigned)f.max, f.unit);
    } else {
      snprintf(error, errorSize, "%s %s: whole numbers from %u to %u %s are allowed. Nothing saved.", f.nameEn,
               missing ? "is missing" : "is not valid", (unsigned)f.min, (unsigned)f.max, f.unit);
    }
    return false;
  }
  return true;
}

}  // namespace profiles
