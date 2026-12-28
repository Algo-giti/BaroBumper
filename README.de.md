# BaroBumper

*[English](README.md)*

Ein Drucksensor-Bumper für Roboter mit einem Schalteingang nach Masse. Ein BMP280 in einem luftdichten, 3D-gedruckten Schlauch (TPU 75A) bemerkt, wenn der Schlauch eingedrückt wird, und die Elektronik zieht den Bumper-Eingang nach Masse, wie ein Mikroschalter. Eingerichtet wird am Handy mit einem ESP32, im Roboter kann danach ein ATtiny85 oder ATtiny45 die Arbeit übernehmen.

| Schaltung | App beim Testen (nachgebildeter Sensor) |
|---|---|
| <img src="docs/bilder/gesamt.svg" alt="Alle Leitungen am ESP32: ATtiny-Sockel, BMP280, Bumper-Ausgang" width="520"> | <img src="docs/bilder/web-lernen-test.png" alt="App beim Testen der Schwelle: Druckkurve, Schwellenlinie und Zähler" width="260"> |

<img src="docs/bilder/foto-aufbau.jpg" alt="Lochrasterplatine mit ESP32 und ATtiny85, BMP280 am Kabel, gedrucktes Bumperteil" width="640">

*Der Prototyp: Platine mit ESP32 und ATtiny85, BMP280 am Kabel, darunter der gedruckte Schlauch aus TPU 75A (orange) mit Halter aus PETG (schwarz), noch in Arbeit.*

## Stand: Prototyp
- **Läuft:** Tischversuch mit ESP32 und BMP280.
- **Noch nicht getestet:** fertiger Schlauch, am Roboter, ATtiny ohne ESP32.
- **Folgt noch:** Druckdateien für Schlauch und Halter.

> [!CAUTION]
> Der BaroBumper ist **keine zertifizierte Sicherheitseinrichtung** und ersetzt keine. Stopp-Knopf und andere Schutzeinrichtungen des Roboters müssen unabhängig davon funktionieren.

Nachbau und Nutzung auf eigene Gefahr. Keine Gewährleistung und keine Haftung für Schäden, soweit gesetzlich zulässig (siehe [Lizenz](LICENSE)).

## Funktionen
- Erkennt Stöße an jeder Stelle des Schlauchs, mit nur einem Sensor
- Druckkurve live im Browser, ohne App und ohne Internet
- Lernt die Schwelle aus ein paar Drücken, vor dem Speichern lässt sie sich testen
- Gleicht langsame Druckänderungen durch Wetter und Wärme aus
- Meldet „ausgelöst“, wenn der Sensor ausfällt
- Bespielt den ATtiny ohne extra Programmiergerät
- Oberfläche auf Deutsch und Englisch

## Schnellstart
1. BMP280 an den ESP32 anschließen: [Verdrahtung](docs/Verdrahtung.md#1-esp32-mit-bmp280)
2. Beide Teile mit [PlatformIO](https://platformio.org/) aufspielen:
   ```
   pio run -t upload      # Firmware
   pio run -t uploadfs    # Weboberfläche
   ```
3. Am Handy das WLAN „BaroBumper“ wählen. Die Einrichtung öffnet sich von selbst.

## Wiki
**[Hier anfangen](docs/Home.md)** · [Teileliste](docs/Teileliste.md) · [Verdrahtung](docs/Verdrahtung.md) · [Inbetriebnahme](docs/Inbetriebnahme.md) · [Bedienung](docs/Bedienung.md) · [ATtiny bespielen](docs/ATtiny.md) · [Einbau](docs/Einbau.md) · [Fehlersuche](docs/Fehlersuche.md) · [Technik](docs/Technik.md) · [Beispiel: Ardumower PCB 1.4](docs/Ardumower-PCB-1.4.md)

## ❤️ Projekt unterstützen
Wenn dir das Projekt gefällt und du die Entwicklung unterstützen möchtest:

[![Donate with PayPal](https://img.shields.io/badge/Donate-PayPal-0070ba?logo=paypal&logoColor=white)](https://paypal.me/algochi)

Danke für deine Unterstützung!

## Vorbild und Lizenz
Vorbild war [bumper4nano](https://github.com/ppet36/bumper4nano), eine Variante des BumperDuino aus dem Ardumower-Projekt. Code wurde daraus nicht übernommen.

Entwickelt mit Unterstützung von Claude (Anthropic).

Copyright © 2026 algo-giti. Lizenz: [GNU General Public License v3.0 oder später](LICENSE) (GPL-3.0-or-later).
