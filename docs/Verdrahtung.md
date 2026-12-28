# Verdrahtung

*English: [Wiring](Wiring.md)*

![Gesamtbild: ESP32 in der Mitte, links ATtiny-Sockel und 3,3-V-Stiftleiste, rechts BMP280 und Bumper-Ausgang](bilder/gesamt.svg)

Das Gesamtbild zeigt alles, was an den ESP32 kommt. Der Bumper-Ausgang (IO17) und die [3,3-V-Stiftleiste](#stromversorgung-33-v-später-statt-usb) werden erst später am Roboter angeschlossen. Pin 8 des Sockels hat hier eine eigene Farbe (hellgrün), in den Einzelbildern ist er rot.

Darunter geht es einzeln weiter: vier Bilder, vier Schritte. Für den Anfang reicht **Schritt 1**, die anderen kommen später dazu.

| Schritt | Wofür | Wann |
|---|---|---|
| [1. ESP32 mit BMP280](#1-esp32-mit-bmp280) | messen, einstellen, lernen | zuerst |
| [2. ESP32 mit ATtiny-Sockel](#2-esp32-mit-attiny-sockel) | ATtiny bespielen | nach dem Lernen |
| [3. ESP32 am Bumper-Eingang](#3-esp32-am-bumper-eingang) | Test am Roboter mit dem ESP32 | wenn gewünscht |
| [4. ATtiny mit BMP280 am Bumper-Eingang](#4-attiny-mit-bmp280-am-bumper-eingang) | fertiger Einbau | zum Schluss |

> [!NOTE]
> Alle Pins sind gegen den Programmcode geprüft. Schritt 1 und 2 sind aufgebaut und laufen (Schritt 2 mit einem ATtiny85), die Schritte 3 und 4 sind **noch nicht getestet**.

> [!WARNING]
> - Vor jedem Löten und Umstecken **USB abziehen** und den **Roboter ausschalten**.
> - Der Sensor verträgt nur **3,3 V**. Der ESP32-Pin **VCC** führt **5 V**: nie an den Sensor.
> - **USB und 3,3-V-Stiftleiste nie gleichzeitig anschließen.** An die Stiftleiste nur **3,3 V** anlegen, keine 5 V.

## Die Pins des ESP32

![D1 mini ESP32 von oben mit allen benutzten Pins](bilder/esp32-pins.svg)

- Das Bild zeigt das Board **von oben**: Bauteile sichtbar, Antenne oben, USB unten.
- Die Pin-Namen sind auf die **Rückseite** gedruckt. Dreht man das Board um, liegt alles **seitenverkehrt**. Vor dem Löten den Namen am Pin ablesen.
- Gebraucht werden nur die **beiden inneren Pinreihen**. Die äußeren können leer bleiben.
- „IO17“ auf dem Board ist dasselbe wie „GPIO17“ im Programm.
- **IO13** ist auf dem Board mit **TCK** beschriftet.
- In den inneren Reihen gibt es nur einen Pin mit **GND** (rechts). Dort treffen sich alle Masseleitungen (Sensor, Sockel, Roboter, Stiftleiste), zum Beispiel über eine kleine Klemme.

## 1. ESP32 mit BMP280

![ESP32 und BMP280 mit farbigen Leitungen](bilder/esp32-bmp280.svg)

| Farbe | BMP280 | ESP32 | Zweck |
|---|---|---|---|
| rot | VCC | 3.3V | Strom für den Sensor |
| schwarz | GND | GND | Masse |
| gelb | SCL | IO22 | Takt |
| blau | SDA | IO21 | Daten |

1. Stiftleiste an das Sensormodul löten oder Litzen direkt einlöten.
2. Die vier Leitungen VCC, GND, SCL und SDA anschließen. Mehr Pins braucht das Modul nicht.
3. Leitungen kurz halten, zum Ausprobieren etwa bis 20 cm.
4. Mit dem Multimeter (Durchgang) prüfen, dass **3.3V und GND nicht verbunden** sind.

Das Modul hat eigene **10-kΩ-Pull-ups**. Zusätzliche Widerstände an SDA und SCL sind nicht nötig.

Wird der Sensor später nicht gefunden: [Fehlersuche](Fehlersuche.md#sensor).

Der Sensor ist das kleine Metallkästchen mit dem Loch. Das Loch muss frei bleiben: kein Kleber, kein Lötzinn.

Weiter mit der [Inbetriebnahme](Inbetriebnahme.md).

## 2. ESP32 mit ATtiny-Sockel

![Sockel für den ATtiny am ESP32, Punkt = Pin 1, mit 100 nF](bilder/esp32-attiny-sockel.svg)

| Farbe | Sockel | Name am ATtiny | ESP32 | Zweck |
|---|---|---|---|---|
| lila | Pin 1 | PB5 / Reset | IO26 | Reset |
| – | Pin 2 | PB3 | frei | – |
| braun | Pin 3 | PB4 | IO16 | Funktionstest |
| schwarz | Pin 4 | GND | GND (innen rechts) | Masse |
| magenta | Pin 5 | PB0 / MOSI | IO23 | Daten zum Chip |
| türkis | Pin 6 | PB1 / MISO | IO19 | Daten vom Chip |
| orange | Pin 7 | PB2 / SCK | IO18 | Takt |
| rot | Pin 8 | VCC | IO13 (Aufdruck **TCK**) | Strom, nur während des Bespielens |

- **Pin 1 finden:** Auf dem Chip ist an Pin 1 ein **Punkt**, oft gibt es zusätzlich eine Kerbe an der oberen Seite. Der Sockel hat dieselbe Kerbe. Gezählt wird gegen den Uhrzeigersinn: links 1 bis 4 nach unten, rechts 5 bis 8 nach oben.
- **Von unten gesehen ist alles gespiegelt.** Beim Löten auf der Unterseite Pin 1 vorher markieren.
- **100 nF** direkt am Sockel zwischen Pin 8 und Pin 4. Die Richtung ist egal.
- An den Sockel kommt **kein BMP280** und keine andere Versorgung. Der Sensor aus Schritt 1 bleibt an seinen eigenen Pins.
- Strom kommt von **IO13** (Aufdruck TCK), nicht von 3.3V. So ist der Sockel stromlos, wenn nichts läuft.

Weiter mit [ATtiny bespielen](ATtiny.md).

## 3. ESP32 am Bumper-Eingang

![ESP32 am Bumper-Eingang der Robotersteuerung](bilder/esp32-eingang.svg)

| Farbe | ESP32 | Roboter | Zweck |
|---|---|---|---|
| grün | IO17 | Bumper-Eingang (Signal) | Ausgang, wie ein Schalter nach Masse |
| schwarz | GND (innen rechts) | GND | gemeinsame Masse |

Der ESP32 läuft beim Test über USB, am besten an einer Powerbank im Roboter.

**Vor dem Anschließen messen:**
1. Roboter ausschalten. Mit dem Multimeter (Durchgang) prüfen, welcher Pin des Bumper-Steckers mit Masse verbunden ist.
2. Roboter einschalten, noch nichts einstecken. Spannung zwischen Signal und Masse messen. Erwartet sind etwa **3,3 V**.
3. Zeigt das Messgerät mehr, zum Beispiel 5 V: **nicht direkt anschließen**, siehe [Eingänge mit 5 V](Technik.md#eingänge-mit-5-v). Bei 0 V ist es kein Eingang für einen Schalter nach Masse oder ihm fehlt der Pull-up.
4. Roboter ausschalten, dann verbinden.

Welcher Stecker und welche Pins das sind, steht in den Unterlagen des Roboters. Beispiel: [Ardumower PCB 1.4](Ardumower-PCB-1.4.md).

## Stromversorgung 3,3 V (später, statt USB)

Soll der ESP32 ohne USB laufen, bekommt er seinen Strom über eine 2-polige Stiftleiste. Sie ist im [Gesamtbild](bilder/gesamt.svg) links unten.

| Farbe | Stiftleiste | ESP32 |
|---|---|---|
| rot | 3,3 V | 3.3V (innen links), zusammen mit VCC des BMP280 |
| schwarz | GND | GND (innen rechts), gemeinsame Masse |

> [!CAUTION]
> - **USB und Stiftleiste nie gleichzeitig anschließen.** Vor dem Einstecken immer erst das andere abziehen, auch zum Aufspielen der Firmware.
> - **Nur 3,3 V anlegen, keine 5 V.**

Die Spannung muss der Roboter bereitstellen, siehe [Einbau](Einbau.md#33-v-versorgung). Bis dahin läuft der ESP32 über USB.

## 4. ATtiny mit BMP280 am Bumper-Eingang

![ATtiny mit BMP280 am Bumper-Eingang, 3,3 V vom Roboter](bilder/attiny-eingang.svg)

> [!CAUTION]
> Die Schaltung braucht eigene **3,3 V** vom Roboter, zusammen etwa 5 mA. Aus dem Bumper-Eingang selbst kommt dafür zu wenig Strom. Mehr dazu: [Einbau](Einbau.md#33-v-versorgung).

| Farbe | ATtiny | Geht an | Zweck |
|---|---|---|---|
| lila | Pin 1 (Reset) | über **10 kΩ** an 3,3 V | verhindert ungewollte Neustarts |
| – | Pin 2 | frei | – |
| grün | Pin 3 (PB4) | Bumper-Eingang (Signal) | Ausgang |
| schwarz | Pin 4 (GND) | GND des BMP280 **und** GND des Roboters | Masse |
| blau | Pin 5 (PB0) | SDA des BMP280 | Daten |
| – | Pin 6 | frei | – |
| gelb | Pin 7 (PB2) | SCL des BMP280 | Takt |
| rot | Pin 8 (VCC) | 3,3 V | Strom |

Am BMP280 kommen wie in Schritt 1 **VCC an 3,3 V** und **GND an Masse**.

- **100 nF** direkt am Chip zwischen Pin 8 und Pin 4.
- SDA und SCL brauchen **keine zusätzlichen Pull-ups**: Das Modul hat eigene mit 10 kΩ (Aufdruck „103“).
- Den Chip **immer mit 3,3 V** betreiben, weil der Sensor an denselben Leitungen hängt.
- Der Chip muss vorher [bespielt](ATtiny.md) sein. Ein leerer Chip arbeitet nicht.

Weiter mit dem [Einbau im Roboter](Einbau.md).
