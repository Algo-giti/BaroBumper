# Example: Ardumower PCB 1.4

*Deutsch: [Beispiel: Ardumower PCB 1.4](Ardumower-PCB-1.4.md)*

This is how BaroBumper connects to an Ardumower with **PCB 1.4 and Grand Central M4** (Sunray firmware). This page supplements [Wiring](Wiring.md) and [Installation](Installation.md), which apply to any robot.

> [!NOTE]
> The sources are the circuit diagram of the board and Sunray 1.0.332. **It has not been tried out on the mower yet.**

Circuit diagram: [Ardumower Platine V1.4 (PDF, in German, Ardumower project)](https://github.com/Ardumower/ardumower/blob/master/Dokumentation/Ardumower%20Platine%20V1.4%20Aufbauanleitung/Ardumower%20Platine%20V1.4%20Schaltplan.pdf), sheets 5 and 23. Firmware: [Sunray](https://github.com/Ardumower/Sunray).

## Connecting to P11

![ESP32 at connector P11 of the Ardumower PCB 1.4](bilder/esp32-p11-en.svg)

The bumper input is connector **P11** (JST XH, 4 pins):

| P11 | Meaning | Controller pin | Connection |
|---|---|---|---|
| 1 and 2 | ground (GND) | – | GND of the ESP32 or ATtiny (pin 4), one pin is enough |
| 3 | bumper right | D38 | output, if the hose is to count as “right” |
| 4 | bumper left | D39 | output, if the hose is to count as “left” |

The output is IO17 of the ESP32 or pin 3 of the ATtiny. Connect it to only **one** side, the other one stays unused.

**Measure before connecting:**
1. Switch the mower off. Use the multimeter (continuity) to check which two pins of P11 are connected to ground: these are pins 1 and 2.
2. Switch the mower on, do not plug anything in yet. Measure the voltage between pin 4 and ground, then between pin 3 and ground. About **3.3 V** is expected each time.
3. If the meter shows something else, for example 5 V: **do not connect it**, find the cause first.
4. Switch the mower off, then connect.

The order of the pins is taken from the circuit diagram. On the board, pin 1 can usually be recognised by its square pad. Please check on your own board which side of the finished connector it is on.

## 3.3 V supply: still open

> [!WARNING]
> **There is no verified solution yet.** ATtiny and BMP280 together need about 5 mA at 3.3 V. P11 cannot supply that: it only has ground and the two signals, and no more than about 0.3 mA comes out of them.

According to the circuit diagram these places are candidates. How they are fused and how much current they can take has **not been checked**:

| Connector | Pin 1 | Pin 2 | Note |
|---|---|---|---|
| P35 “DHT22” | IOREF, 3.3 V with Grand Central | GND | voltage fits directly |
| P19 “Tilt” | +5VP | GND | 5 V: only with a 3.3 V regulator |
| P40 “UserSwitch” | +5VP | GND | 5 V: only with a 3.3 V regulator |

Until this is settled: use the **ESP32 with a USB power bank** for testing.

## Sunray
- The bumper must be enabled. This is set in the `config.h` of Sunray. Look up there which switch it is in your version, it has not been checked here.
- Nothing needs to be inverted: BaroBumper behaves like a switch to ground.
- Sunray ignores the bumper for a short dead time after starting to drive. That is intended.

## Technical data of the input
- Per signal: 300 Ω in series, 10 kΩ pull-up to IOREF, protection diode BAV99. IOREF comes from the controller, with the Grand Central M4 it is 3.3 V.
- Sunray: `INPUT_PULLUP`, pressed = LOW, interrupt on every edge, no debouncing.
- With a **5 V controller** (e.g. Arduino Mega) the input is at 5 V. Then see [Inputs with 5 V](Technical-details.md#inputs-with-5-v).
