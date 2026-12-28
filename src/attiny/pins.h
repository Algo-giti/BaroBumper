// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Pins of the ATtiny45/85 (port B). PB3 stays free, PB5 stays reset.
#pragma once
#include <avr/io.h>

constexpr uint8_t PIN_SDA = PB0;  // also ISP MOSI
constexpr uint8_t PIN_SCL = PB2;  // also ISP SCK
constexpr uint8_t PIN_OUT = PB4;  // open drain, not an ISP pin
