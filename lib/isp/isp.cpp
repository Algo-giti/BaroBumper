// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "isp.h"

#include "attiny_fuses.h"

namespace isp {

namespace {

// SCK low and high must each last more than 2 CPU clocks: 2 us at 1 MHz (new chip).
constexpr uint16_t SCK_HALF_US = 5;

constexpr uint16_t OFF_MS = 50;           // discharge the 100 nF
constexpr uint16_t SUPPLY_WAIT_MS = 20;   // for the weak supply to come up
constexpr uint16_t ENTER_MS = 25;         // reset low until programming enable, min. 20
constexpr uint16_t RESET_PULSE_US = 20;
constexpr uint8_t ENTER_TRIES = 8;
constexpr uint16_t WRITE_MS = 6;          // flash page, EEPROM byte: min. 4.5
constexpr uint16_t ERASE_MS = 12;         // chip erase, fuse: min. 9

constexpr uint8_t PAGE_BYTES = 64;        // ATtiny45 and 85

constexpr uint16_t START_MS = 150;        // start-up time of our fuses is 64 ms
constexpr uint16_t TEST_MS = 600;         // longer than the watchdog (250 ms) plus start-up
constexpr uint16_t TEST_STEP_MS = 5;

struct Known {
  Chip chip;
  uint8_t signature[3];
};
constexpr Known KNOWN[] = {
    {Chip::Tiny85, {0x1E, 0x93, 0x0B}},
    {Chip::Tiny45, {0x1E, 0x92, 0x06}},
};

struct Fuse {
  uint8_t write;        // second byte of the write command
  uint8_t read0, read1;
  uint8_t value;
  uint8_t mask;         // implemented bits
};
constexpr Fuse FUSES[] = {
    {0xA4, 0x50, 0x08, attiny::FUSE_EXT, 0x01},
    {0xA0, 0x50, 0x00, attiny::FUSE_LOW, 0xFF},
    {0xA8, 0x58, 0x08, attiny::FUSE_HIGH, 0xFF},
};

class Programmer {
 public:
  explicit Programmer(Port& port) : p_(port) {}

  Status check() {
    connect();
    p_.idle();
    return s_;
  }

  Status program(const Image& image) {
    if (connect()) {
      const Firmware& fw = s_.chip == Chip::Tiny85 ? image.tiny85 : image.tiny45;
      erase();
      writeFlash(fw);
      // Fuses only after thousands of bytes were read back without an error:
      // a bad contact must not corrupt a fuse command.
      if (verifyFlash(fw) && writeEeprom(image.eeprom, image.eepromLen) && writeFuses()) functionTest();
    }
    p_.idle();
    return s_;
  }

 private:
  Port& p_;
  Status s_ = {};

  void enter(Step step) {
    s_.step = step;
    s_.percent = 0;
    p_.report(s_);
  }

  void progress(uint16_t done, uint16_t total) {
    s_.percent = (uint8_t)(100UL * done / total);
    p_.report(s_);
  }

  bool fail(Error e) {
    s_.error = e;
    return false;
  }

  uint8_t transfer(uint8_t out) {
    uint8_t in = 0;
    for (uint8_t i = 0; i < 8; i++) {
      p_.mosi(out & 0x80);
      out = (uint8_t)(out << 1);
      p_.delayUs(SCK_HALF_US);
      p_.sck(true);
      in = (uint8_t)(in << 1) | (p_.miso() ? 1 : 0);
      p_.delayUs(SCK_HALF_US);
      p_.sck(false);
    }
    return in;
  }

  uint8_t command(uint8_t a, uint8_t b, uint8_t c, uint8_t d = 0) {
    transfer(a);
    transfer(b);
    transfer(c);
    return transfer(d);
  }

  // Off, then on with reset and SCK low. A rotated chip conducts like a diode
  // across the supply, so full current is only enabled if the voltage comes up.
  bool powerUp() {
    p_.idle();
    p_.delayMs(OFF_MS);
    p_.supply(Supply::Weak);
    for (uint16_t i = 0; i < SUPPLY_WAIT_MS; i++) {
      p_.delayMs(1);
      if (p_.supplyOk()) {
        p_.supply(Supply::Full);
        return true;
      }
    }
    return fail(Error::Supply);
  }

  bool connect() {
    enter(Step::Connect);
    if (!powerUp()) return false;
    p_.delayMs(ENTER_MS);
    for (uint8_t tries = ENTER_TRIES; !programmingEnable(); tries--) {
      if (tries == 1) return fail(Error::NoChip);
      p_.reset(true);  // out of step: start again
      p_.delayUs(RESET_PULSE_US);
      p_.reset(false);
      p_.delayMs(ENTER_MS);
    }
    return identify();
  }

  // In step, the chip echoes the second byte while the third is sent.
  bool programmingEnable() {
    transfer(0xAC);
    transfer(0x53);
    const uint8_t echo = transfer(0);
    transfer(0);
    return echo == 0x53;
  }

  bool identify() {
    uint8_t* sig = s_.signature;
    for (uint8_t i = 0; i < 3; i++) sig[i] = command(0x30, 0, i);
    for (const Known& k : KNOWN) {
      if (sig[0] == k.signature[0] && sig[1] == k.signature[1] && sig[2] == k.signature[2]) s_.chip = k.chip;
    }
    if (s_.chip != Chip::None) return true;
    const bool blank = sig[0] == sig[1] && sig[1] == sig[2] && (sig[0] == 0x00 || sig[0] == 0xFF);
    return fail(blank ? Error::NoChip : Error::WrongChip);
  }

  void erase() {
    enter(Step::Erase);
    command(0xAC, 0x80, 0);
    p_.delayMs(ERASE_MS);
  }

  // Bytes behind the firmware up to the end of its last page are 0xFF.
  static uint16_t pages(const Firmware& fw) { return (fw.len + PAGE_BYTES - 1) / PAGE_BYTES; }
  static uint8_t byteAt(const Firmware& fw, uint16_t addr) { return addr < fw.len ? fw.data[addr] : 0xFF; }

  void writeFlash(const Firmware& fw) {
    enter(Step::FlashWrite);
    const uint16_t n = pages(fw);
    for (uint16_t page = 0; page < n; page++) {
      const uint16_t start = page * PAGE_BYTES;
      for (uint8_t i = 0; i < PAGE_BYTES; i += 2) {  // low byte first
        command(0x40, 0, i / 2, byteAt(fw, start + i));
        command(0x48, 0, i / 2, byteAt(fw, start + i + 1));
      }
      const uint16_t word = start / 2;
      command(0x4C, (uint8_t)(word >> 8), (uint8_t)word);
      p_.delayMs(WRITE_MS);
      progress(page + 1, n);
    }
  }

  bool verifyFlash(const Firmware& fw) {
    enter(Step::FlashVerify);
    const uint16_t n = pages(fw);
    for (uint16_t page = 0; page < n; page++) {
      for (uint8_t i = 0; i < PAGE_BYTES; i++) {
        const uint16_t addr = page * PAGE_BYTES + i;
        const uint16_t word = addr / 2;
        if (command(addr & 1 ? 0x28 : 0x20, (uint8_t)(word >> 8), (uint8_t)word) != byteAt(fw, addr)) {
          return fail(Error::Verify);
        }
      }
      p_.delayMs(1);
      progress(page + 1, n);
    }
    return true;
  }

  bool writeEeprom(const uint8_t* data, uint8_t len) {
    enter(Step::EepromWrite);
    for (uint8_t i = 0; i < len; i++) {
      command(0xC0, 0, i, data[i]);
      p_.delayMs(WRITE_MS);
      progress(i + 1, len);
    }
    enter(Step::EepromVerify);
    for (uint8_t i = 0; i < len; i++) {
      if (command(0xA0, 0, i) != data[i]) return fail(Error::Verify);
    }
    return true;
  }

  bool fuseOk(const Fuse& f) { return ((command(f.read0, f.read1, 0) ^ f.value) & f.mask) == 0; }

  // Fuses that are already right are not written again.
  bool writeFuses() {
    enter(Step::Fuses);
    for (const Fuse& f : FUSES) {
      if (fuseOk(f)) continue;
      command(0xAC, f.write, 0, f.value);
      p_.delayMs(ERASE_MS);
    }
    for (const Fuse& f : FUSES) {
      if (!fuseOk(f)) return fail(Error::Verify);
    }
    return true;
  }

  // Normal start without a sensor: the firmware has to report "triggered".
  // The high level before proves that PB4 is not simply stuck low.
  bool functionTest() {
    enter(Step::FunctionTest);
    if (!powerUp()) return false;
    p_.delayMs(TEST_STEP_MS);
    if (!p_.output()) return fail(Error::OutputLow);
    p_.reset(true);
    p_.delayMs(START_MS);
    for (uint16_t t = 0; t < TEST_MS; t += TEST_STEP_MS) {
      if (p_.output()) return fail(Error::OutputHigh);
      p_.delayMs(TEST_STEP_MS);
      progress(t + TEST_STEP_MS, TEST_MS);
    }
    return true;
  }
};

}  // namespace

Status check(Port& port) { return Programmer(port).check(); }
Status program(Port& port, const Image& image) { return Programmer(port).program(image); }

}  // namespace isp
