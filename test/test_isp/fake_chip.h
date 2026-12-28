// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ATtiny45/85 in the programming socket, simulated at pin level:
// serial programming (datasheet 2586Q, chapter 20.5) and the start of the firmware.
#pragma once
#include <string.h>

#include "isp.h"

class FakeChip : public isp::Port {
 public:
  // Setup of a test
  bool present = true;
  bool rotated = false;          // supply is short-circuited by the chip
  uint8_t signature[3] = {0x1E, 0x93, 0x0B};
  uint16_t flashSize = 8192;
  int enterFailures = 0;         // so many programming enables get lost
  int badFlashAddr = -1;         // bit 0 of this byte always reads as 1
  int badEepromAddr = -1;
  bool fusesStuck = false;       // fuse writes have no effect
  bool outputStuckLow = false;   // PB4 shorted
  bool firmwareHangs = false;    // watchdog resets again and again
  bool firmwareSilent = false;   // never pulls PB4 low

  // Memory: like new
  uint8_t flash[8192];
  uint8_t eeprom[512];
  uint8_t low = 0x62, high = 0xDF, ext = 0xFF;

  // Observed
  int erases = 0, pageWrites = 0, eepromWrites = 0, fuseWrites = 0, lockWrites = 0;
  int unknownCommands = 0;
  int reports = 0;
  bool reportsInOrder = true;
  const char* violation = nullptr;  // first violation of the datasheet
  uint64_t us = 0;                  // simulated time

  FakeChip() {
    memset(flash, 0x00, sizeof flash);  // old content, must be erased first
    memset(eeprom, 0xFF, sizeof eeprom);
    memset(page_, 0xFF, sizeof page_);
  }

  int writes() const { return erases + pageWrites + eepromWrites + fuseWrites + lockWrites; }
  bool isIdle() const { return !power_ && !reset_ && !sck_ && !mosi_; }

  // ---------- Port ----------
  void idle() override {
    power_ = full_ = false;
    reset_ = sck_ = mosi_ = false;
    leaveProgramming();
  }
  void supply(isp::Supply s) override {
    if (s == isp::Supply::Full && rotated) violate("full supply on a rotated chip");
    if (!power_) {
      if (reset_ || sck_) violate("reset and SCK must be low at power-up");
      resetLowSince_ = us;
    }
    power_ = true;
    full_ = s == isp::Supply::Full;
  }
  bool supplyOk() override { return power_ && !rotated; }

  void reset(bool h) override {
    if (h == reset_) return;
    reset_ = h;
    if (h) {
      startedAt_ = us;
      leaveProgramming();
    } else {
      resetLowSince_ = us;
    }
  }

  void sck(bool h) override {
    if (h == sck_) return;
    // More than 2 CPU clocks each, new chip: 1 MHz
    if (us - sckSince_ <= 2) violate("SCK too fast");
    sck_ = h;
    sckSince_ = us;
    if (!alive() || reset_) return;
    if (h) {
      in_ = (uint8_t)(in_ << 1) | (mosi_ ? 1 : 0);
      if (++bits_ == 8) byteReceived();
    } else {
      out_ = (uint8_t)(out_ << 1);
      if (bits_ == 8) {
        bits_ = 0;
        out_ = next_;
      }
    }
  }
  void mosi(bool h) override { mosi_ = h; }
  bool miso() override { return alive() && !reset_ && (out_ & 0x80); }

  bool output() override {
    if (outputStuckLow) return false;
    if (!alive() || !reset_ || firmwareSilent) return true;  // pull-up
    if (flash[0] == 0xFF) return true;                       // erased
    // Start-up time 64 ms (our fuses), then the firmware pulls low.
    const uint64_t run = (us - startedAt_) / 1000;
    return firmwareHangs ? run % (64 + 250) < 64 : run < 64;
  }

  void delayUs(uint16_t t) override { us += t; }
  void delayMs(uint16_t t) override { us += t * 1000ULL; }

  void report(const isp::Status& s) override {
    reports++;
    if (s.step < last_.step || (s.step == last_.step && s.percent < last_.percent) || s.percent > 100) {
      reportsInOrder = false;
    }
    last_ = s;
  }

 private:
  bool power_ = false, full_ = false, reset_ = false, sck_ = false, mosi_ = false;
  uint64_t resetLowSince_ = 0, startedAt_ = 0, sckSince_ = 0, busyUntil_ = 0;
  bool enabled_ = false;
  uint8_t in_ = 0, out_ = 0, next_ = 0, bits_ = 0;
  uint8_t cmd_[4] = {}, n_ = 0;
  uint8_t page_[64];
  isp::Status last_ = {};

  void violate(const char* what) {
    if (!violation) violation = what;
  }
  bool alive() const { return present && !rotated && power_; }

  void leaveProgramming() {
    enabled_ = false;
    in_ = out_ = next_ = bits_ = n_ = 0;
  }

  void busy(uint32_t t) { busyUntil_ = us + t; }

  void byteReceived() {
    cmd_[n_++] = in_;
    next_ = in_;  // echo of the last byte, replaced by data if there is some
    if (!enabled_) {
      next_ = 0;
      if (n_ == 2 && cmd_[0] == 0xAC && cmd_[1] == 0x53) {
        if (us - resetLowSince_ < 20000) violate("less than 20 ms before programming enable");
        if (enterFailures > 0) {
          enterFailures--;
        } else {
          enabled_ = true;
          next_ = 0x53;
        }
      }
    } else if (n_ == 1 && us < busyUntil_) {
      violate("command while a write is running");
    } else if (n_ == 3) {
      next_ = read();
    } else if (n_ == 4) {
      execute();
    }
    if (n_ == 4) n_ = 0;
  }

  uint16_t byteAddr() const { return (uint16_t)((((cmd_[1] << 8) | cmd_[2]) * 2) % flashSize); }
  uint16_t eepromAddr() const { return (uint16_t)((((cmd_[1] & 1) << 8) | cmd_[2]) % (flashSize / 16)); }

  uint8_t flashAt(uint16_t a) const { return flash[a] | (a == badFlashAddr ? 1 : 0); }

  uint8_t read() const {
    switch (cmd_[0]) {
      case 0x30: return signature[cmd_[2] & 3];
      case 0x20: return flashAt(byteAddr());
      case 0x28: return flashAt(byteAddr() + 1);
      case 0xA0: return eeprom[eepromAddr()] | (eepromAddr() == badEepromAddr ? 1 : 0);
      case 0x50: return cmd_[1] == 0x08 ? ext : low;
      case 0x58: return cmd_[1] == 0x08 ? high : 0xFF;
      default: return cmd_[2];
    }
  }

  void execute() {
    switch (cmd_[0]) {
      case 0x30: case 0x20: case 0x28: case 0xA0: case 0x50: case 0x58: break;  // reads
      case 0x40: page_[(cmd_[2] & 31) * 2] = cmd_[3]; break;
      case 0x48: page_[(cmd_[2] & 31) * 2 + 1] = cmd_[3]; break;
      case 0x4C:
        pageWrites++;
        for (int i = 0; i < 64; i++) flash[(byteAddr() & ~63) + i] &= page_[i];  // can only clear bits
        memset(page_, 0xFF, sizeof page_);
        busy(4500);
        break;
      case 0xC0:
        eepromWrites++;
        eeprom[eepromAddr()] = cmd_[3];
        busy(4000);
        break;
      case 0xAC: executeAc(); break;
      default: unknownCommands++;
    }
  }

  void executeAc() {
    if (cmd_[1] == 0x53) return;  // programming enable
    if (cmd_[1] == 0x80) {
      erases++;
      memset(flash, 0xFF, sizeof flash);
      if (high & 0x08) memset(eeprom, 0xFF, sizeof eeprom);  // EESAVE not programmed
      busy(9000);
      return;
    }
    if ((cmd_[1] & 0xE0) == 0xE0) {
      lockWrites++;
      return;
    }
    uint8_t* fuse = cmd_[1] == 0xA0 ? &low : cmd_[1] == 0xA8 ? &high : cmd_[1] == 0xA4 ? &ext : nullptr;
    if (!fuse) {
      unknownCommands++;
      return;
    }
    fuseWrites++;
    if (!fusesStuck) *fuse = cmd_[3];
    busy(9000);
  }
};
