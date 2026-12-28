// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Web interface: WiFi (home network from NVS, otherwise open hotspot with
// captive portal for setup), mDNS, web server (files from LittleFS) and
// WebSocket live stream.
// Everything runs in its own task on core 0; the measurement loop on
// core 1 only pushes samples into g_samples and never waits for the network.
#pragma once

namespace web {

// Starts the network task and returns immediately.
void start();

}  // namespace web
