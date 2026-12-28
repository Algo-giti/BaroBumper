// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "learning.h"

#include <Arduino.h>

#include "settings.h"

namespace {

struct Command {
  learning::Request request;
  uint16_t arg;
};

QueueHandle_t queue;  // web tasks -> measurement loop

learn::Learn learner;  // measurement loop only
trial::Trial tester;   // measurement loop only

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;  // guards both copies (both cores)
learn::Status publishedLearn = {};
trial::Status publishedTrial = {};

void startTrial(uint32_t nowMs) {
  const learn::Status& l = learner.status();
  if (!l.usable) return;
  // Hold and tracking time as they will be stored together with the threshold
  bumper::Config c = settings::all().learned;
  c.thresholdPa = l.thresholdPa;
  tester.start(c, learner.pressStartPa(), nowMs);
}

void execute(const Command& c, uint32_t nowMs) {
  using learning::Request;
  switch (c.request) {
    case Request::Start: learner.start((uint8_t)c.arg, nowMs); break;
    case Request::Cancel: learner.cancel(nowMs); break;
    case Request::Select: learner.select((uint8_t)c.arg, true); break;
    case Request::Deselect: learner.select((uint8_t)c.arg, false); break;
    case Request::Remove: learner.remove((uint8_t)c.arg); break;
    case Request::Again: learner.again((uint8_t)c.arg, nowMs); break;
    case Request::Threshold: learner.setThreshold(c.arg); break;
    case Request::TestStart: startTrial(nowMs); break;
    case Request::TestStop: tester.stop(); break;
    case Request::TestReset: tester.resetCount(); break;
    case Request::Contact: tester.contact(nowMs); break;
  }
}

}  // namespace

namespace learning {

void begin() { queue = xQueueCreate(16, sizeof(Command)); }

bool request(Request r, uint16_t arg) {
  const Command c = {r, arg};
  return xQueueSend(queue, &c, 0) == pdTRUE;
}

learn::Status status() {
  portENTER_CRITICAL(&mux);
  learn::Status s = publishedLearn;
  portEXIT_CRITICAL(&mux);
  return s;
}

trial::Status trialStatus() {
  portENTER_CRITICAL(&mux);
  trial::Status s = publishedTrial;
  portEXIT_CRITICAL(&mux);
  return s;
}

bumper::Config config() {
  const trial::Status t = trialStatus();
  return t.active ? t.cfg : settings::get();
}

void update(uint32_t pa, uint32_t zeroPa, bumper::State s, uint32_t nowMs) {
  learner.update(pa, nowMs);
  tester.update(pa, zeroPa, s, nowMs);
}

bool tick(uint32_t nowMs) {
  Command c;
  while (xQueueReceive(queue, &c, 0) == pdTRUE) execute(c, nowMs);
  learner.tick(nowMs);

  // The trial belongs to the finished recording and follows its threshold.
  // While no press is selected, the last one stays on trial.
  const learn::Status& l = learner.status();
  if (l.phase != learn::Phase::Done) {
    tester.stop();
  } else if (l.usable) {
    tester.setThreshold(l.thresholdPa);
  }
  tester.tick(nowMs);

  // This core is the only writer of the published copies.
  const trial::Status& t = tester.status();
  const trial::Status before = publishedTrial;
  if (l.seq == publishedLearn.seq && t.seq == before.seq) return false;
  portENTER_CRITICAL(&mux);
  publishedLearn = l;
  publishedTrial = t;
  portEXIT_CRITICAL(&mux);

  const bool changed =
      t.active != before.active || (t.active && t.cfg.thresholdPa != before.cfg.thresholdPa);
  if (changed && t.active) {
    Serial.printf("# test: threshold %u Pa, temporary, not saved\n", t.cfg.thresholdPa);
  } else if (changed) {
    Serial.printf("# test ended%s\n", t.lost ? ": no page connected for 60 s" : "");
  }
  return changed;
}

}  // namespace learning
