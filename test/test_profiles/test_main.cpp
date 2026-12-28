// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// PC tests for the two sets of settings: pio test -e native
#include <string.h>
#include <unity.h>

#include <map>
#include <string>

#include "profiles.h"

using bumper::Config;
using bumper::DEFAULTS;
using profiles::Id;
using profiles::Profiles;
using profiles::Result;

// NVS replacement; load() after a change = restart
class FakeStore : public profiles::Store {
 public:
  std::map<std::string, uint16_t> data;
  bool broken = false;
  bool get(const char* key, uint16_t& value) override {
    auto it = data.find(key);
    if (it == data.end()) return false;
    value = it->second;
    return true;
  }
  bool put(const char* key, uint16_t value) override {
    // NVS accepts at most 15 characters per key
    TEST_ASSERT_LESS_OR_EQUAL(15, strlen(key));
    if (broken) return false;
    data[key] = value;
    return true;
  }
};

static FakeStore store;
static char error[128];

void setUp() { store = FakeStore(); }
void tearDown() {}

static void check(const Config& want, const Config& got) {
  TEST_ASSERT_EQUAL_UINT16(want.thresholdPa, got.thresholdPa);
  TEST_ASSERT_EQUAL_UINT16(want.holdMs, got.holdMs);
  TEST_ASSERT_EQUAL_UINT16(want.trackS, got.trackS);
}

#define CHECK_RESULT(want, got) TEST_ASSERT_EQUAL_INT((int)(want), (int)(got))
#define CHECK_ID(want, got) TEST_ASSERT_EQUAL_INT((int)(want), (int)(got))

static void test_empty_store() {
  const Profiles p = profiles::load(store);
  check(DEFAULTS, p.own);
  check(DEFAULTS, p.current());
  TEST_ASSERT_FALSE(p.hasLearned);
  CHECK_ID(Id::Own, p.active);
}

// Values of older versions: own set and active, whatever the old flag says.
static void test_update_keeps_old_values() {
  for (int flag = -1; flag <= 1; flag++) {
    setUp();
    store.data = {{"thr", 175}, {"hold", 450}, {"track", 60}};
    if (flag >= 0) store.data["learned"] = (uint16_t)flag;
    const auto before = store.data;
    const Profiles p = profiles::load(store);
    check({175, 450, 60}, p.own);
    check({175, 450, 60}, p.current());
    CHECK_ID(Id::Own, p.active);
    TEST_ASSERT_FALSE(p.hasLearned);
    TEST_ASSERT_TRUE(before == store.data);
  }
}

// ... and they survive learning, choosing and going back.
static void test_update_then_learn() {
  store.data = {{"thr", 175}, {"hold", 450}, {"track", 60}, {"learned", 1}};
  Profiles p = profiles::load(store);
  CHECK_RESULT(Result::Ok, profiles::saveLearned(p, store, 80));
  CHECK_RESULT(Result::Ok, profiles::activate(p, store, Id::Learned));
  p = profiles::load(store);
  check({80, DEFAULTS.holdMs, DEFAULTS.trackS}, p.current());
  CHECK_RESULT(Result::Ok, profiles::activate(p, store, Id::Own));
  p = profiles::load(store);
  check({175, 450, 60}, p.current());
}

static void test_old_value_missing_or_invalid() {
  store.data = {{"thr", 175}};
  check({175, DEFAULTS.holdMs, DEFAULTS.trackS}, profiles::load(store).own);
  store.data = {{"thr", 5}, {"hold", 450}, {"track", 60}};
  check(DEFAULTS, profiles::load(store).own);
}

static void test_learning_changes_only_learned() {
  Profiles p = profiles::load(store);
  profiles::saveOwn(p, store, {300, 500, 30});
  CHECK_RESULT(Result::Ok, profiles::saveLearned(p, store, 120));
  for (int restart = 0; restart < 2; restart++) {
    check({300, 500, 30}, p.own);
    check({300, 500, 30}, p.current());  // learning does not switch
    check({120, DEFAULTS.holdMs, DEFAULTS.trackS}, p.learned);
    TEST_ASSERT_TRUE(p.hasLearned);
    CHECK_ID(Id::Own, p.active);
    p = profiles::load(store);
  }
}

static void test_input_changes_only_own() {
  Profiles p = profiles::load(store);
  profiles::saveLearned(p, store, 120);
  profiles::activate(p, store, Id::Learned);
  CHECK_RESULT(Result::Ok, profiles::saveOwn(p, store, {300, 500, 30}));
  for (int restart = 0; restart < 2; restart++) {
    check({300, 500, 30}, p.own);
    check({120, DEFAULTS.holdMs, DEFAULTS.trackS}, p.learned);
    check(p.learned, p.current());
    CHECK_ID(Id::Learned, p.active);
    p = profiles::load(store);
  }
}

static void test_copy() {
  Profiles p = profiles::load(store);
  profiles::saveOwn(p, store, {300, 500, 30});
  CHECK_RESULT(Result::NotLearned, profiles::copyLearnedToOwn(p, store));
  check({300, 500, 30}, p.own);

  profiles::saveLearned(p, store, 120);
  CHECK_RESULT(Result::Ok, profiles::copyLearnedToOwn(p, store));
  p = profiles::load(store);
  check(p.learned, p.own);
  CHECK_ID(Id::Own, p.active);

  profiles::saveOwn(p, store, {121, 0, 5});  // independent again
  TEST_ASSERT_EQUAL_UINT16(120, profiles::load(store).learned.thresholdPa);
}

static void test_learned_needs_learning() {
  Profiles p = profiles::load(store);
  CHECK_RESULT(Result::NotLearned, profiles::activate(p, store, Id::Learned));
  CHECK_ID(Id::Own, p.active);
  TEST_ASSERT_TRUE(store.data.empty());
}

// Damaged learned set: not selectable, the own values take over.
static void test_damaged_learned_set() {
  Profiles p = profiles::load(store);
  profiles::saveOwn(p, store, {300, 500, 30});
  profiles::saveLearned(p, store, 120);
  profiles::activate(p, store, Id::Learned);
  const auto good = store.data;

  store.data["l_track"] = 0;
  p = profiles::load(store);
  TEST_ASSERT_FALSE(p.hasLearned);
  check({300, 500, 30}, p.current());
  CHECK_ID(Id::Own, p.active);

  store.data = good;
  store.data.erase("l_hold");
  TEST_ASSERT_FALSE(profiles::load(store).hasLearned);

  store.data = good;
  store.data["active"] = 7;
  CHECK_ID(Id::Own, profiles::load(store).active);
}

static void test_invalid_values_change_nothing() {
  Profiles p = profiles::load(store);
  CHECK_RESULT(Result::Invalid, profiles::saveOwn(p, store, {19, 200, 10}));
  CHECK_RESULT(Result::Invalid, profiles::saveOwn(p, store, {100, 5001, 10}));
  CHECK_RESULT(Result::Invalid, profiles::saveOwn(p, store, {100, 200, 4}));
  CHECK_RESULT(Result::Invalid, profiles::saveLearned(p, store, 5001));
  check(DEFAULTS, p.own);
  TEST_ASSERT_FALSE(p.hasLearned);
  TEST_ASSERT_TRUE(store.data.empty());
}

static void test_storing_fails() {
  Profiles p = profiles::load(store);
  store.broken = true;
  CHECK_RESULT(Result::NotStored, profiles::saveOwn(p, store, {300, 500, 30}));
  check({300, 500, 30}, p.current());  // until the restart
  CHECK_RESULT(Result::NotStored, profiles::saveLearned(p, store, 120));
  CHECK_RESULT(Result::NotStored, profiles::activate(p, store, Id::Learned));
}

static void test_parse_id() {
  Id id = Id::Own;
  TEST_ASSERT_TRUE(profiles::parseId("learned", id));
  CHECK_ID(Id::Learned, id);
  TEST_ASSERT_TRUE(profiles::parseId("own", id));
  CHECK_ID(Id::Own, id);
  for (const char* bad : {"", "Own", "own ", "1"}) TEST_ASSERT_FALSE(profiles::parseId(bad, id));
  TEST_ASSERT_FALSE(profiles::parseId(nullptr, id));
}

static void test_parse_number() {
  uint16_t n = 7;
  TEST_ASSERT_TRUE(profiles::parseNumber("1", 1, 8, n));
  TEST_ASSERT_EQUAL_UINT16(1, n);
  TEST_ASSERT_TRUE(profiles::parseNumber("65535", 0, UINT16_MAX, n));
  TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, n);
  for (const char* bad : {(const char*)nullptr, "", "0", "9", "-1", "1.5", "65537"}) {
    TEST_ASSERT_FALSE(profiles::parseNumber(bad, 1, 8, n));
  }
  TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, n);
}

static bool parse(const char* thr, const char* hold, const char* track, Config& c, bool german = true) {
  error[0] = 0;
  return profiles::parseConfig(thr, hold, track, c, error, sizeof error, german);
}

static void test_parse_config_accepts() {
  Config c;
  TEST_ASSERT_TRUE(parse("20", "0", "5", c));
  check(bumper::CONFIG_MIN, c);
  TEST_ASSERT_TRUE(parse("5000", "5000", "3600", c));
  check(bumper::CONFIG_MAX, c);
  TEST_ASSERT_TRUE(parse("00100", "200", "10", c));
  check({100, 200, 10}, c);
}

static void test_parse_config_rejects() {
  Config c;
  // 65636 and 4294967396 would be 100 after an overflow
  for (const char* bad : {"19", "5001", "-100", "+100", "100.5", "100,5", "1e2", "0x64", " 100", "100 ", "abc",
                          "65636", "4294967396", "99999999999999999999"}) {
    TEST_ASSERT_FALSE_MESSAGE(parse(bad, "200", "10", c), bad);
    TEST_ASSERT_EQUAL_STRING(
        "Schwelle ist unzulässig: Erlaubt sind ganze Zahlen von 20 bis 5000 Pa. Nichts gespeichert.", error);
  }
  TEST_ASSERT_FALSE(parse("100", "5001", "10", c));
  TEST_ASSERT_EQUAL_STRING(
      "Haltezeit ist unzulässig: Erlaubt sind ganze Zahlen von 0 bis 5000 ms. Nichts gespeichert.", error);
  TEST_ASSERT_FALSE(parse("100", "200", "4", c));
  TEST_ASSERT_EQUAL_STRING(
      "Nachführzeit ist unzulässig: Erlaubt sind ganze Zahlen von 5 bis 3600 s. Nichts gespeichert.", error);
  for (const char* missing : {(const char*)nullptr, ""}) {
    TEST_ASSERT_FALSE(parse("100", "200", missing, c));
    TEST_ASSERT_EQUAL_STRING(
        "Nachführzeit fehlt: Erlaubt sind ganze Zahlen von 5 bis 3600 s. Nichts gespeichert.", error);
  }
}

static void test_parse_config_english() {
  Config c;
  TEST_ASSERT_FALSE(parse("19", "200", "10", c, false));
  TEST_ASSERT_EQUAL_STRING("Threshold is not valid: whole numbers from 20 to 5000 Pa are allowed. Nothing saved.",
                           error);
  TEST_ASSERT_FALSE(parse("100", "200", nullptr, c, false));
  TEST_ASSERT_EQUAL_STRING("Tracking time is missing: whole numbers from 5 to 3600 s are allowed. Nothing saved.",
                           error);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_empty_store);
  RUN_TEST(test_update_keeps_old_values);
  RUN_TEST(test_update_then_learn);
  RUN_TEST(test_old_value_missing_or_invalid);
  RUN_TEST(test_learning_changes_only_learned);
  RUN_TEST(test_input_changes_only_own);
  RUN_TEST(test_copy);
  RUN_TEST(test_learned_needs_learning);
  RUN_TEST(test_damaged_learned_set);
  RUN_TEST(test_invalid_values_change_nothing);
  RUN_TEST(test_storing_fails);
  RUN_TEST(test_parse_id);
  RUN_TEST(test_parse_number);
  RUN_TEST(test_parse_config_accepts);
  RUN_TEST(test_parse_config_rejects);
  RUN_TEST(test_parse_config_english);
  return UNITY_END();
}
