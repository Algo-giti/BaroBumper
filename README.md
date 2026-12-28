# BaroBumper

*[Deutsch](README.de.md)*

A pressure-sensor bumper for robots with a switch input to ground. A BMP280 in an airtight, 3D-printed hose (TPU 75A) notices when the hose is squeezed, and the electronics pull the bumper input to ground, just like a microswitch. You set it up from your phone with an ESP32; an ATtiny85 or ATtiny45 can then do the job in the robot.

| Circuit | App during a test (simulated sensor) |
|---|---|
| <img src="docs/bilder/gesamt-en.svg" alt="All wires at the ESP32: ATtiny socket, BMP280, bumper output" width="520"> | <img src="docs/bilder/web-lernen-test-en.png" alt="App testing the threshold: pressure curve, threshold line and trigger counter" width="260"> |

<img src="docs/bilder/foto-aufbau.jpg" alt="Perfboard with ESP32 and ATtiny85, BMP280 on a cable, 3D-printed bumper part" width="640">

*The prototype: board with ESP32 and ATtiny85, BMP280 on its cable, below it the 3D-printed hose in TPU 75A (orange) with its PETG holder (black), still in progress.*

## Status: prototype
- **Works:** bench setup with ESP32 and BMP280.
- **Not tested yet:** finished hose, on a robot, ATtiny without the ESP32.
- **Coming later:** 3D print files for hose and holder.

> [!CAUTION]
> BaroBumper is **not a certified safety device** and does not replace one. The stop button and other protective devices of the robot must work independently of it.

Build and use it at your own risk. No warranty and no liability for damages, to the extent permitted by law (see [licence](LICENSE)).

## Features
- Detects bumps anywhere along the hose with a single sensor
- Live pressure curve in the browser, no app or internet needed
- Learns the threshold from a few presses and lets you test it before saving
- Compensates for slow pressure changes from weather and heat
- Reports “triggered” if the sensor fails
- Programs the ATtiny without a separate programmer
- Interface in English and German

## Quick start
1. Connect the BMP280 to the ESP32: [Wiring](docs/Wiring.md#1-esp32-with-bmp280)
2. Flash both parts with [PlatformIO](https://platformio.org/):
   ```
   pio run -t upload      # firmware
   pio run -t uploadfs    # web interface
   ```
3. On your phone, join the Wi-Fi “BaroBumper”. The setup page opens by itself.

## Wiki
**[Start here](docs/Home-en.md)** · [Parts list](docs/Parts-list.md) · [Wiring](docs/Wiring.md) · [Getting started](docs/Getting-started.md) · [Operation](docs/Operation.md) · [Programming the ATtiny](docs/ATtiny-en.md) · [Installation](docs/Installation.md) · [Troubleshooting](docs/Troubleshooting.md) · [Technical details](docs/Technical-details.md) · [Example: Ardumower PCB 1.4](docs/Ardumower-PCB-1.4-en.md)

## ❤️ Support this project
If you like this project and want to support its development:

[![Donate with PayPal](https://img.shields.io/badge/Donate-PayPal-0070ba?logo=paypal&logoColor=white)](https://paypal.me/algochi)

Thank you for your support!

## Credits and licence
Inspired by [bumper4nano](https://github.com/ppet36/bumper4nano), a variant of the BumperDuino from the Ardumower project. No code was taken from it.

Developed with the help of Claude (Anthropic).

Copyright © 2026 algo-giti. Licensed under the [GNU General Public License v3.0 or later](LICENSE) (GPL-3.0-or-later).
