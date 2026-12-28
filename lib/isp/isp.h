// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Programs an ATtiny85/45 over ISP (datasheet 2586Q, chapter 20.5) and tests it.
// No Arduino/ESP32 dependency (PC tests: pio test -e native).
//
// Order: signature, erase, flash, EEPROM, fuses, function test. Nothing is
// written unless the signature is known. Only the fuse values from
// attiny_fuses.h are ever written, lock bits never.
#pragma once
#include <stdint.h>

namespace isp {

enum class Chip : uint8_t { None, Tiny85, Tiny45 };

enum class Step : uint8_t {
  Connect,  // supply, programming mode, signature
  Erase,
  FlashWrite,
  FlashVerify,
  EepromWrite,
  EepromVerify,
  Fuses,  // write and verify
  FunctionTest,
};

enum class Error : uint8_t {
  None,
  Supply,      // supply does not come up: chip rotated or short circuit
  NoChip,      // no answer
  WrongChip,   // unknown signature, nothing written
  Verify,      // read back differs, see step
  OutputLow,   // function test: PB4 already low while the chip is held in reset
  OutputHigh,  // function test: PB4 not (permanently) low after the start
};

struct Status {
  Step step;          // current step, with an error: the step that failed
  uint8_t percent;    // of this step
  Error error;
  Chip chip;
  uint8_t signature[3];
};

struct Firmware {
  const uint8_t* data;
  uint16_t len;
};

struct Image {
  Firmware tiny85, tiny45;
  const uint8_t* eeprom;  // written from address 0
  uint8_t eepromLen;
};

enum class Supply : uint8_t {
  Weak,  // current limited to a few mA
  Full,  // also switches on the pull-up at PB4
};

// Access to the socket. Implemented for the ESP32 and by the PC tests.
class Port {
 public:
  virtual void idle() = 0;  // everything off: supply, reset, SCK, MOSI low, inputs without pull-up
  virtual void supply(Supply s) = 0;
  virtual bool supplyOk() = 0;  // level at the supply pin is high
  virtual void reset(bool high) = 0;
  virtual void sck(bool high) = 0;
  virtual void mosi(bool high) = 0;
  virtual bool miso() = 0;
  virtual bool output() = 0;  // PB4
  virtual void delayUs(uint16_t us) = 0;
  virtual void delayMs(uint16_t ms) = 0;  // must let other tasks run
  virtual void report(const Status& s) = 0;  // progress

 protected:
  ~Port() = default;
};

// Both leave the socket idle, whatever happens.
Status check(Port& port);  // reads the signature only
Status program(Port& port, const Image& image);

}  // namespace isp
