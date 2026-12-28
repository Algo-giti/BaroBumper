# Parts list

*Deutsch: [Teileliste](Teileliste.md)*

## For trying out and learning

| Part | Quantity | What to look for |
|---|---|---|
| **D1 mini ESP32** (module ESP32-WROOM-32, USB-C) | 1 | Marked “MINI D1 ESP32” on the back. Other ESP32 boards work too, but their pins are in different places: go by the IO number, not by the position in the picture. Boards with ESP32-WROVER do not work, they use IO16 and IO17 internally. |
| **BMP280 module**, 3.3 V, 6 pins | 1 | Marked “GY-BM E/P 280”. The similar BME280 works as well. With a pin header to solder on. |
| **Hose**, 3D-printed in TPU 75A | depends on the robot | Hollow, airtight and soft enough to be squeezed easily with one finger. |
| **Holder**, 3D-printed in PETG | depends on the robot | Carries the hose and is attached to the robot. |
| **USB-C cable** | 1 | Must carry data. Charging-only cables do not work. |
| Stranded wire or jumper wires | a few | Several colours, ideally as in the pictures. |

## For programming the ATtiny

| Part | Quantity | What to look for |
|---|---|---|
| **ATtiny85** or **ATtiny45**, DIP-8 package | 1 | Both work. The ATtiny85 has more headroom. |
| **IC socket DIP-8** | 1 | Stays at the ESP32, the chip is only inserted for programming. |
| **100 nF capacitor**, ceramic | 1 | Marked “104”. No polarity. |

## For the installation in the robot

| Part | Quantity | What to look for |
|---|---|---|
| **100 nF capacitor**, ceramic | 1 | A second one, right at the ATtiny. |
| **10 kΩ resistor** | 1 | Bands brown, black, orange, gold. |
| Second IC socket DIP-8 | 1 | Recommended: the chip can then be taken out for programming. |
| Perfboard, small | 1 | |
| Connector for the bumper input | 1 | Depends on the robot. For the [Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md): JST XH, 4 pins. |
| Pin header, 2 pins | 1 | Only if the ESP32 is to run without USB later. For [3.3 V and GND](Wiring.md#33-v-supply-later-instead-of-usb). |
| 3.3 V supply | – | From the robot, about 5 mA, see [Installation](Installation.md#33-v-supply). |

## Tools
- Soldering iron and solder
- Multimeter (voltage and continuity)
- PC with USB (Windows, macOS or Linux) and a phone
- Hot glue to fix and seal the sensor, see [Installation](Installation.md#2-glue-in-the-sensor)

Next: [Wiring](Wiring.md)
