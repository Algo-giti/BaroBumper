// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Lock-free single-producer/single-consumer ring buffer for pressure samples.
// Producer: measurement loop (core 1). Consumer: network task (core 0).
// The producer never blocks: if the buffer is full the sample is dropped
// for the web view only (serial output and measurement are unaffected).
#pragma once
#include <stdint.h>
#include <atomic>

struct Sample {
  uint32_t ms;  // millis() at readout
  uint32_t pa;  // pressure in Pa
};

template <uint32_t N>  // N must be a power of two
class SampleRing {
  static_assert((N & (N - 1)) == 0, "N must be a power of two");

 public:
  bool push(const Sample& s) {
    uint32_t h = head_.load(std::memory_order_relaxed);
    if (h - tail_.load(std::memory_order_acquire) >= N) {
      dropped_.fetch_add(1, std::memory_order_relaxed);
      return false;
    }
    buf_[h & (N - 1)] = s;
    head_.store(h + 1, std::memory_order_release);
    return true;
  }

  bool pop(Sample& s) {
    uint32_t t = tail_.load(std::memory_order_relaxed);
    if (t == head_.load(std::memory_order_acquire)) return false;
    s = buf_[t & (N - 1)];
    tail_.store(t + 1, std::memory_order_release);
    return true;
  }

  uint32_t dropped() const { return dropped_.load(std::memory_order_relaxed); }

 private:
  Sample buf_[N];
  std::atomic<uint32_t> head_{0};
  std::atomic<uint32_t> tail_{0};
  std::atomic<uint32_t> dropped_{0};
};

// Shared between measurement and network (defined in main.cpp)
extern SampleRing<512> g_samples;
extern std::atomic<uint32_t> g_rate;          // measurements in the last second
extern std::atomic<bool> g_serialOut;         // per-sample serial output on/off
extern std::atomic<uint8_t> g_state;          // bumper::State
extern std::atomic<uint32_t> g_zeroPa;        // zero point in Pa, 0 = none yet
extern std::atomic<bool> g_zeroRequest;       // set by the web: take a new zero point
