# Beispiel: Ardumower PCB 1.4

*English: [Example: Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md)*

So kommt der BaroBumper an einen Ardumower mit **PCB 1.4 und Grand Central M4** (Firmware Sunray). Die Seite ergänzt [Verdrahtung](Verdrahtung.md) und [Einbau](Einbau.md), die für jeden Roboter gelten.

> [!NOTE]
> Quelle sind der Schaltplan der Platine und Sunray 1.0.332. **Am Mäher ausprobiert ist es noch nicht.**

Schaltplan: [Ardumower Platine V1.4 (PDF, Ardumower-Projekt)](https://github.com/Ardumower/ardumower/blob/master/Dokumentation/Ardumower%20Platine%20V1.4%20Aufbauanleitung/Ardumower%20Platine%20V1.4%20Schaltplan.pdf), Blatt 5 und 23. Firmware: [Sunray](https://github.com/Ardumower/Sunray).

## Anschluss an P11

![ESP32 am Stecker P11 des Ardumower PCB 1.4](bilder/esp32-p11.svg)

Der Bumper-Eingang ist der Stecker **P11** (JST XH, 4-polig):

| P11 | Bedeutung | Controller-Pin | Anschluss |
|---|---|---|---|
| 1 und 2 | Masse (GND) | – | GND von ESP32 oder ATtiny (Pin 4), ein Pin reicht |
| 3 | Bumper rechts | D38 | Ausgang, falls der Schlauch als „rechts“ gelten soll |
| 4 | Bumper links | D39 | Ausgang, falls der Schlauch als „links“ gelten soll |

Der Ausgang ist IO17 des ESP32 oder Pin 3 des ATtiny. Ihn nur an **eine** Seite legen, die andere bleibt frei.

**Vor dem Anschließen messen:**
1. Mäher ausschalten. Mit dem Multimeter (Durchgang) prüfen, welche beiden Pins von P11 mit Masse verbunden sind: Das sind Pin 1 und 2.
2. Mäher einschalten, noch nichts einstecken. Spannung zwischen Pin 4 und Masse messen, danach zwischen Pin 3 und Masse. Erwartet sind jeweils etwa **3,3 V**.
3. Zeigt das Messgerät etwas anderes, zum Beispiel 5 V: **nicht anschließen**, erst die Ursache klären.
4. Mäher ausschalten, dann verbinden.

Die Reihenfolge der Pins stammt aus dem Schaltplan. Auf der Platine ist Pin 1 meist am eckigen Lötauge zu erkennen. Auf welcher Seite er beim fertigen Stecker liegt, bitte am eigenen Board prüfen.

## 3,3-V-Versorgung: noch offen

> [!WARNING]
> **Hier fehlt noch eine geprüfte Lösung.** ATtiny und BMP280 brauchen zusammen etwa 5 mA bei 3,3 V. P11 kann das nicht liefern: Dort liegen nur Masse und die beiden Signale, mehr als etwa 0,3 mA kommt nicht heraus.

Laut Schaltplan kommen diese Stellen in Frage. Wie sie abgesichert sind und wie viel Strom sie vertragen, ist **nicht geprüft**:

| Stecker | Pin 1 | Pin 2 | Hinweis |
|---|---|---|---|
| P35 „DHT22“ | IOREF, mit Grand Central 3,3 V | GND | Spannung passt direkt |
| P19 „Tilt“ | +5VP | GND | 5 V: nur mit 3,3-V-Regler |
| P40 „UserSwitch“ | +5VP | GND | 5 V: nur mit 3,3-V-Regler |

Bis das geklärt ist: zum Testen den **ESP32 mit USB-Powerbank** nehmen.

## Sunray
- Der Bumper muss eingeschaltet sein. Das steht in der `config.h` von Sunray. Welcher Schalter es in der eigenen Version ist, dort nachsehen, hier ist es nicht geprüft.
- Umgekehrt (invertiert) werden muss nichts: Der BaroBumper verhält sich wie ein Schalter nach Masse.
- Kurz nach dem Losfahren ignoriert Sunray den Bumper für eine kleine Totzeit. Das ist gewollt.

## Technische Daten des Eingangs
- Je Signal: 300 Ω in Reihe, 10 kΩ Pull-up nach IOREF, Schutzdiode BAV99. IOREF kommt vom Controller, beim Grand Central M4 sind das 3,3 V.
- Sunray: `INPUT_PULLUP`, gedrückt = LOW, Interrupt bei jeder Flanke, keine Entprellung.
- Mit einem **5-V-Controller** (z. B. Arduino Mega) liegen am Eingang 5 V. Dann gilt [Eingänge mit 5 V](Technik.md#eingänge-mit-5-v).
