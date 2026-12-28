# BaroBumper

*Deutsch: [Start](Home.md)*

![Overview: ESP32 in the middle, ATtiny socket and 3.3 V pin header on the left, BMP280 and bumper output on the right](bilder/gesamt-en.svg)

*All wires at the ESP32 at a glance. Step by step: [Wiring](Wiring.md).*

A pressure-sensor bumper made from a 3D-printed, air-filled hose, for robots with a switch input to ground: when the robot runs into an obstacle, the hose is squeezed. A pressure sensor notices, and the electronics report it to the robot controller like an ordinary switch.

![Principle: hose with pressure sensor, output clear or triggered](bilder/prinzip-en.svg)

> [!IMPORTANT]
> **Prototype.** The bench setup with ESP32 and BMP280 works, and an ATtiny85 has been programmed. The finished hose, the installation on a robot and the ATtiny without the ESP32 have not been tested yet.

> [!CAUTION]
> BaroBumper is **not a certified safety device** and does not replace one. The stop button and other protective devices of the robot must work independently of it.

Build and use it at your own risk. No warranty and no liability for damages, to the extent permitted by law (see [licence](#inspiration-and-licence)).

## How it works

![Three steps: try out and learn, program the ATtiny, install](bilder/uebersicht-en.svg)

1. **On the bench:** The ESP32 measures the pressure and shows it on your phone. Press the hose a few times and it suggests when to trigger. You can try that out right away.
2. **Program:** The ESP32 writes firmware and values to a small chip, the ATtiny.
3. **Install:** ATtiny and sensor go into the robot. The ESP32 is no longer needed there.

For trying it out on the robot, the ESP32 itself works too, powered over USB.

## What it can do
- Detect bumps anywhere along the hose with a single sensor
- Show the pressure curve live on your phone, without an app and without internet
- Learn the trigger threshold from 1 to 8 presses and test it before saving
- Compensate for weather and heat as long as the pressure changes slowly
- Report “triggered” if the sensor is missing or broken, instead of failing unnoticed
- Program ATtiny85 and ATtiny45 without a separate programmer
- Interface in English and German

## Contents

If you want to build one, it is best to go through the pages in this order.

**Build**
- [Parts list](Parts-list.md) – what you need
- [Wiring](Wiring.md) – all connections with pictures

**Set up**
- [Getting started](Getting-started.md) – flash the firmware, set up Wi-Fi, first test
- [Operation](Operation.md) – live view, settings, learning

**Into the robot**
- [Programming the ATtiny](ATtiny-en.md)
- [Installation](Installation.md) – hose, sensor, connection
- [Example: Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md)

**Help and details**
- [Troubleshooting](Troubleshooting.md)
- [Technical details](Technical-details.md) – how it works inside

## Does it fit my robot?
Yes, if the controller has an input for a **switch to ground** (pressed = LOW, with a pull-up) that works with **3.3 V**. Do not connect it directly to 5 V, see [Inputs with 5 V](Technical-details.md#inputs-with-5-v).

A worked example: [Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md).

## Inspiration and licence
BaroBumper was inspired by [bumper4nano](https://github.com/ppet36/bumper4nano), a variant of the BumperDuino from the Ardumower project. No code was taken from it. BaroBumper is licensed under GPL-3.0-or-later.
