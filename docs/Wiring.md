# Wiring

*Deutsch: [Verdrahtung](Verdrahtung.md)*

![Overview: ESP32 in the middle, ATtiny socket and 3.3 V pin header on the left, BMP280 and bumper output on the right](bilder/gesamt-en.svg)

The overview shows everything that connects to the ESP32. The bumper output (IO17) and the [3.3 V pin header](#33-v-supply-later-instead-of-usb) are only connected later on the robot. Pin 8 of the socket has its own colour here (light green), in the single pictures it is red.

Below, it continues piece by piece: four pictures, four steps. **Step 1** is enough to begin with, the others come later.

| Step | What for | When |
|---|---|---|
| [1. ESP32 with BMP280](#1-esp32-with-bmp280) | measure, adjust, learn | first |
| [2. ESP32 with ATtiny socket](#2-esp32-with-attiny-socket) | program the ATtiny | after learning |
| [3. ESP32 at the bumper input](#3-esp32-at-the-bumper-input) | test on the robot with the ESP32 | if you like |
| [4. ATtiny with BMP280 at the bumper input](#4-attiny-with-bmp280-at-the-bumper-input) | final installation | at the end |

> [!NOTE]
> All pins have been checked against the source code. Steps 1 and 2 have been built and work (step 2 with an ATtiny85), steps 3 and 4 have **not been tested yet**.

> [!WARNING]
> - Before soldering or changing wires, always **unplug USB** and **switch off the robot**.
> - The sensor only tolerates **3.3 V**. The ESP32 pin **VCC** carries **5 V**: never connect it to the sensor.
> - **Never connect USB and the 3.3 V pin header at the same time.** Only apply **3.3 V** to the pin header, not 5 V.

## The pins of the ESP32

![D1 mini ESP32 from above with all pins used](bilder/esp32-pins-en.svg)

- The picture shows the board **from above**: components visible, antenna up, USB down.
- The pin names are printed on the **back**. If you turn the board over, everything is **mirrored**. Read the name at the pin before soldering.
- Only the **two inner pin rows** are needed. The outer ones can stay empty.
- “IO17” on the board is the same as “GPIO17” in the code.
- **IO13** is marked **TCK** on the board.
- The inner rows have only one **GND** pin (right). All ground wires meet there (sensor, socket, robot, pin header), for example with a small terminal.

## 1. ESP32 with BMP280

![ESP32 and BMP280 with coloured wires](bilder/esp32-bmp280-en.svg)

| Colour | BMP280 | ESP32 | Purpose |
|---|---|---|---|
| red | VCC | 3.3V | power for the sensor |
| black | GND | GND | ground |
| yellow | SCL | IO22 | clock |
| blue | SDA | IO21 | data |

1. Solder the pin header to the sensor module, or solder wires in directly.
2. Connect the four wires VCC, GND, SCL and SDA. The module needs no other pins.
3. Keep the wires short, up to about 20 cm for trying out.
4. Check with the multimeter (continuity) that **3.3V and GND are not connected**.

The module has its own **10 kΩ pull-ups**. No additional resistors are needed on SDA and SCL.

If the sensor is not found later: [Troubleshooting](Troubleshooting.md#sensor).

The sensor is the small metal box with the hole. The hole must stay open: no glue, no solder.

Continue with [Getting started](Getting-started.md).

## 2. ESP32 with ATtiny socket

![Socket for the ATtiny at the ESP32, dot = pin 1, with 100 nF](bilder/esp32-attiny-sockel-en.svg)

| Colour | Socket | Name on the ATtiny | ESP32 | Purpose |
|---|---|---|---|---|
| purple | pin 1 | PB5 / reset | IO26 | reset |
| – | pin 2 | PB3 | unused | – |
| brown | pin 3 | PB4 | IO16 | function test |
| black | pin 4 | GND | GND (inner right) | ground |
| magenta | pin 5 | PB0 / MOSI | IO23 | data to the chip |
| turquoise | pin 6 | PB1 / MISO | IO19 | data from the chip |
| orange | pin 7 | PB2 / SCK | IO18 | clock |
| red | pin 8 | VCC | IO13 (marked **TCK**) | power, only while programming |

- **Finding pin 1:** The chip has a **dot** at pin 1, often also a notch at the top. The socket has the same notch. Count anticlockwise: 1 to 4 down the left side, 5 to 8 up the right side.
- **Seen from below everything is mirrored.** When soldering on the underside, mark pin 1 first.
- **100 nF** right at the socket between pin 8 and pin 4. Either way round.
- **No BMP280** and no other supply goes to the socket. The sensor from step 1 stays on its own pins.
- Power comes from **IO13** (marked TCK), not from 3.3V. That way the socket has no power while nothing is running.

Continue with [Programming the ATtiny](ATtiny-en.md).

## 3. ESP32 at the bumper input

![ESP32 at the bumper input of the robot controller](bilder/esp32-eingang-en.svg)

| Colour | ESP32 | Robot | Purpose |
|---|---|---|---|
| green | IO17 | bumper input (signal) | output, like a switch to ground |
| black | GND (inner right) | GND | common ground |

For the test the ESP32 runs on USB, ideally from a power bank in the robot.

**Measure before connecting:**
1. Switch the robot off. Use the multimeter (continuity) to find out which pin of the bumper connector is connected to ground.
2. Switch the robot on, do not plug anything in yet. Measure the voltage between signal and ground. About **3.3 V** is expected.
3. If the meter shows more, for example 5 V: **do not connect it directly**, see [Inputs with 5 V](Technical-details.md#inputs-with-5-v). At 0 V it is not an input for a switch to ground, or it has no pull-up.
4. Switch the robot off, then connect.

The documentation of your robot tells you which connector and which pins these are. Example: [Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md).

## 3.3 V supply (later, instead of USB)

If the ESP32 is to run without USB, it gets its power through a 2-pin header. It is at the bottom left of the [overview](bilder/gesamt-en.svg).

| Colour | Pin header | ESP32 |
|---|---|---|
| red | 3.3 V | 3.3V (inner left), together with VCC of the BMP280 |
| black | GND | GND (inner right), common ground |

> [!CAUTION]
> - **Never connect USB and the pin header at the same time.** Always unplug one before plugging in the other, also for flashing the firmware.
> - **Only apply 3.3 V, not 5 V.**

The robot has to provide this voltage, see [Installation](Installation.md#33-v-supply). Until then the ESP32 runs on USB.

## 4. ATtiny with BMP280 at the bumper input

![ATtiny with BMP280 at the bumper input, 3.3 V from the robot](bilder/attiny-eingang-en.svg)

> [!CAUTION]
> The circuit needs its own **3.3 V** from the robot, about 5 mA in total. The bumper input itself does not supply enough current. More about this: [Installation](Installation.md#33-v-supply).

| Colour | ATtiny | Goes to | Purpose |
|---|---|---|---|
| purple | pin 1 (reset) | 3.3 V via **10 kΩ** | prevents unwanted restarts |
| – | pin 2 | unused | – |
| green | pin 3 (PB4) | bumper input (signal) | output |
| black | pin 4 (GND) | GND of the BMP280 **and** GND of the robot | ground |
| blue | pin 5 (PB0) | SDA of the BMP280 | data |
| – | pin 6 | unused | – |
| yellow | pin 7 (PB2) | SCL of the BMP280 | clock |
| red | pin 8 (VCC) | 3.3 V | power |

On the BMP280, as in step 1, **VCC goes to 3.3 V** and **GND to ground**.

- **100 nF** right at the chip between pin 8 and pin 4.
- SDA and SCL need **no additional pull-ups**: the module has its own 10 kΩ ones (marked “103”).
- **Always run the chip on 3.3 V**, because the sensor is on the same wires.
- The chip must be [programmed](ATtiny-en.md) first. A blank chip does nothing.

Continue with the [Installation](Installation.md).
