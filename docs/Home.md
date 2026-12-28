# BaroBumper

*English: [Home](Home-en.md)*

![Gesamtbild: ESP32 in der Mitte, links ATtiny-Sockel und 3,3-V-Stiftleiste, rechts BMP280 und Bumper-Ausgang](bilder/gesamt.svg)

*Alle Leitungen am ESP32 auf einen Blick. Schritt für Schritt: [Verdrahtung](Verdrahtung.md).*

Ein Drucksensor-Bumper aus einem 3D-gedruckten, luftgefüllten Schlauch, für Roboter mit einem Schalteingang nach Masse: Fährt der Roboter gegen ein Hindernis, wird der Schlauch eingedrückt. Ein Drucksensor bemerkt das, und die Elektronik meldet es der Robotersteuerung wie ein gewöhnlicher Schalter.

![Prinzip: Schlauch mit Drucksensor, Ausgang frei oder ausgelöst](bilder/prinzip.svg)

> [!IMPORTANT]
> **Prototyp.** Der Tischversuch mit ESP32 und BMP280 läuft, ein ATtiny85 ließ sich bespielen. Noch nicht getestet sind der fertige Schlauch, der Einbau am Roboter und der ATtiny ohne ESP32.

> [!CAUTION]
> Der BaroBumper ist **keine zertifizierte Sicherheitseinrichtung** und ersetzt keine. Stopp-Knopf und andere Schutzeinrichtungen des Roboters müssen unabhängig davon funktionieren.

Nachbau und Nutzung auf eigene Gefahr. Keine Gewährleistung und keine Haftung für Schäden, soweit gesetzlich zulässig (siehe [Lizenz](#vorbild-und-lizenz)).

## So läuft es ab

![Drei Schritte: ausprobieren und lernen, ATtiny bespielen, einbauen](bilder/uebersicht.svg)

1. **Auf dem Tisch:** Der ESP32 misst den Druck und zeigt ihn auf dem Handy. Ein paarmal auf den Schlauch drücken, und er schlägt vor, ab wann ausgelöst wird. Das lässt sich gleich ausprobieren.
2. **Bespielen:** Der ESP32 schreibt Programm und Werte in einen kleinen Chip, den ATtiny.
3. **Einbauen:** ATtiny und Sensor kommen in den Roboter. Der ESP32 wird dort nicht mehr gebraucht.

Zum Ausprobieren am Roboter geht auch der ESP32 selbst, versorgt über USB.

## Was es kann
- Stöße an jeder Stelle des Schlauchs erkennen, mit nur einem Sensor
- Druckkurve live auf dem Handy, ohne App und ohne Internet
- Auslöseschwelle durch Drücken lernen (1- bis 8-mal) und vor dem Speichern testen
- Wetter und Wärme ausgleichen, solange sich der Druck langsam ändert
- Bei fehlendem oder defektem Sensor „ausgelöst“ melden, statt unbemerkt auszufallen
- ATtiny85 und ATtiny45 ohne extra Programmiergerät bespielen
- Oberfläche auf Deutsch und Englisch

## Inhalt

Wer nachbaut, geht die Seiten am besten in dieser Reihenfolge durch.

**Bauen**
- [Teileliste](Teileliste.md) – was man braucht
- [Verdrahtung](Verdrahtung.md) – alle Anschlüsse mit Bildern

**Einrichten**
- [Inbetriebnahme](Inbetriebnahme.md) – Firmware aufspielen, WLAN einrichten, erster Test
- [Bedienung](Bedienung.md) – Live, Einstellungen, Lernen

**In den Roboter**
- [ATtiny bespielen](ATtiny.md)
- [Einbau im Roboter](Einbau.md) – Schlauch, Sensor, Anschluss
- [Beispiel: Ardumower PCB 1.4](Ardumower-PCB-1.4.md)

**Hilfe und Technik**
- [Fehlersuche](Fehlersuche.md)
- [Technik](Technik.md) – wie es innen arbeitet

## Passt das zu meinem Roboter?
Ja, wenn die Steuerung einen Eingang für einen **Schalter nach Masse** hat (gedrückt = LOW, mit Pull-up) und dieser mit **3,3 V** arbeitet. Bei 5 V nicht direkt anschließen, siehe [Eingänge mit 5 V](Technik.md#eingänge-mit-5-v).

Ein ausgearbeitetes Beispiel: [Ardumower PCB 1.4](Ardumower-PCB-1.4.md).

## Vorbild und Lizenz
Vorbild war [bumper4nano](https://github.com/ppet36/bumper4nano), eine Variante des BumperDuino aus dem Ardumower-Projekt. Code wurde daraus nicht übernommen. BaroBumper steht unter der GPL-3.0-or-later.
