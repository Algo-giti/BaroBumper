# Teileliste

*English: [Parts list](Parts-list.md)*

## Zum Ausprobieren und Lernen

| Teil | Anzahl | Worauf achten |
|---|---|---|
| **D1 mini ESP32** (Modul ESP32-WROOM-32, USB-C) | 1 | Aufdruck „MINI D1 ESP32“ auf der Rückseite. Andere ESP32-Boards gehen auch, dort liegen die Pins aber anders: nach der IO-Nummer gehen, nicht nach der Lage im Bild. Boards mit ESP32-WROVER gehen nicht, dort sind IO16 und IO17 intern belegt. |
| **BMP280-Modul**, 3,3 V, 6 Pins | 1 | Aufdruck „GY-BM E/P 280“. Der ähnliche BME280 geht ebenfalls. Mit Stiftleiste zum Anlöten. |
| **Schlauch**, 3D-gedruckt aus TPU 75A | nach Roboter | Innen hohl, luftdicht und so weich, dass er sich mit einem Finger leicht eindrücken lässt. |
| **Halter**, 3D-gedruckt aus PETG | nach Roboter | Trägt den Schlauch und wird am Roboter befestigt. |
| **USB-C-Kabel** | 1 | Muss Daten übertragen. Reine Ladekabel gehen nicht. |
| Litze oder Steckkabel | einige | Mehrere Farben, am besten wie in den Bildern. |

## Zum Bespielen des ATtiny

| Teil | Anzahl | Worauf achten |
|---|---|---|
| **ATtiny85** oder **ATtiny45**, Bauform DIP-8 | 1 | Beide gehen. Der ATtiny85 hat mehr Reserve. |
| **IC-Sockel DIP-8** | 1 | Bleibt am ESP32, der Chip wird nur zum Bespielen eingesetzt. |
| **Kondensator 100 nF**, Keramik | 1 | Aufdruck „104“. Keine Polung. |

## Für den Einbau im Roboter

| Teil | Anzahl | Worauf achten |
|---|---|---|
| **Kondensator 100 nF**, Keramik | 1 | Zweites Stück, direkt an den ATtiny. |
| **Widerstand 10 kΩ** | 1 | Ringe braun, schwarz, orange, gold. |
| Zweiter IC-Sockel DIP-8 | 1 | Empfohlen: Dann lässt sich der Chip zum Bespielen herausnehmen. |
| Lochrasterplatine, klein | 1 | |
| Stecker für den Bumper-Eingang | 1 | Je nach Roboter. Beim [Ardumower PCB 1.4](Ardumower-PCB-1.4.md): JST XH, 4-polig. |
| Stiftleiste, 2-polig | 1 | Nur, wenn der ESP32 später ohne USB laufen soll. Für [3,3 V und GND](Verdrahtung.md#stromversorgung-33-v-später-statt-usb). |
| 3,3-V-Versorgung | – | Vom Roboter, etwa 5 mA, siehe [Einbau](Einbau.md#33-v-versorgung). |

## Werkzeug
- Lötkolben und Lötzinn
- Multimeter (Spannung und Durchgang)
- PC mit USB (Windows, macOS oder Linux) und ein Handy
- Heißkleber zum Einkleben und Abdichten des Sensors, siehe [Einbau](Einbau.md#2-sensor-einkleben)

Weiter: [Verdrahtung](Verdrahtung.md)
