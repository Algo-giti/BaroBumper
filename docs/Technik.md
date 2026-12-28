# Technik

*English: [Technical details](Technical-details.md)*

Kurz für alle, die es genauer wissen oder etwas ändern wollen. Zum Nachbauen braucht man diese Seite nicht.

## Auslösen
- **Los** bei Druck ≥ Nullpunkt + Schwelle. **Frei** unter der halben Schwelle und nach Ablauf der Haltezeit, gezählt ab der Auslösung.
- **Nullpunkt:** Mittel der ersten 32 Messungen (ca. 0,2 s), danach gleitender Mittelwert mit der Nachführzeit. Während der Auslösung eingefroren.
- **Sensorfehler:** 100 ms ohne gültigen Wert, zählt als ausgelöst. Ungültig sind Übertragungsfehler, Werte außerhalb 30 000 bis 200 000 Pa und der Rohwert 0x80000 (Sensor hat nicht gemessen). Danach geht es mit dem alten Nullpunkt weiter. Am ESP32 getestet: Sensor im Betrieb abgezogen, Ausgang LOW, nach dem Anstecken wieder frei.
- **Kurze Aussetzer** unter 100 ms ändern weder Zustand noch Nullpunkt. Der Sensor wird nach einem Lesefehler sofort neu eingerichtet, ohne neue Werte nach 30 ms.
- **Ausgang:** ausgelöst LOW, frei hochohmig (Open-Drain, wie ein Schalter nach Masse). Bis das Programm läuft und ohne Strom ist er nicht definiert.
- **Lernen:** Ein Druck zählt ab dem Dreifachen des Rauschens, mindestens 10 Pa. Schwelle: anfangs 50 % vom Mittelwert der ausgewählten Drücke, einstellbar von 20 bis 200 %. Der Bereich ist zusätzlich begrenzt: mindestens das Dreifache des Rauschens und 20 Pa, höchstens 5000 Pa. Ein eingestellter Wert bleibt in Pa stehen, wenn sich die Auswahl ändert, und wird nur auf den neuen Bereich begrenzt. Vor dem Neuaufnehmen eines Drucks wird 1 s lang nur der Nullpunkt neu gemessen, das Rauschen bleibt vom Anfang.
- **Test:** Die vorläufige Schwelle steht nur im Arbeitsspeicher, dazu Haltezeit und Nachführzeit von „Gelernt“. Der ESP32 fragt jede Sekunde nach, ob noch eine Seite verbunden ist (WebSocket-Ping, das beantwortet der Browser selbst). 60 s ohne Antwort beenden den Test. Irgendeine offene Seite genügt, auch auf einem anderen Gerät.

Schwelle, Haltezeit, Nachführzeit und die Grenzen beim Lernen (40 Pa, Dreifaches, 10 Pa) sind **geschätzt**, bis Messwerte vom echten Schlauch vorliegen.

## Sensor
[BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf) (Datenblatt) über I²C mit 400 kHz (ESP32), Adresse 0x76 oder 0x77 (wird gesucht), Oversampling ×1, Filter aus, Standby 0,5 ms. Am ESP32 gemessen: etwa 166 Messungen pro Sekunde. ATtiny im Simulator: 145 bis 167.

## ESP32
- Messung, Auslösen und Ausgang laufen allein auf Kern 1. WLAN und Webserver laufen auf Kern 0. Nur beim Einschalten des WLANs kann die Messung für wenige Millisekunden stocken.
- Live-Daten: WebSocket `/ws`, alle 50 ms ein Binärpaket (Aufbau in `src/web.cpp` bei `mainLoop`). Lernen, ATtiny und Einstellungen kommen als JSON.
- WLAN: 15 s Versuch, dann Hotspot (192.168.4.1). Ist ein Heim-WLAN gespeichert, wird es im Hotspot jede Minute neu versucht, solange kein Gerät verbunden ist.
- Zugangsdaten und Einstellungen liegen unverschlüsselt im NVS (Bereiche `wlan` und `bumper`).
- Schlüssel in `bumper`: `thr`, `hold`, `track` = Eigene (dieselben wie in älteren Versionen, deshalb geht beim Update nichts verloren), `l_thr`, `l_hold`, `l_track` = Gelernt, `active` = 0 Eigene, 1 Gelernt. Der alte Merker `learned` wird nicht mehr gelesen.

| Schnittstelle (POST) | Wirkung |
|---|---|
| `/api/settings` (`thr`, `hold`, `track`) | Eigene Werte speichern |
| `/api/copy`, `/api/defaults` | Gelernte Werte oder Standardwerte in Eigene |
| `/api/active` (`set` = `own` oder `learned`) | Aktiven Satz wählen |
| `/api/zero` | Nullpunkt neu setzen |
| `/api/learn/start` (`count` = 1 bis 8), `/cancel` | Lernen starten, abbrechen oder verwerfen |
| `/api/learn/select`, `/deselect`, `/remove`, `/again` (`press` = 1 bis 8) | Druck an- oder abwählen, löschen, neu aufnehmen |
| `/api/learn/threshold` (`thr` = 20 bis 5000) | Vorläufige Schwelle in Pa, wird auf den erlaubten Bereich begrenzt |
| `/api/test/start`, `/stop` | Test mit der vorläufigen Schwelle |
| `/api/test/reset` | Zähler und letzten Druck im Test zurücksetzen |
| `/api/learn/apply` (`thr` = angezeigte Schwelle) | In Gelernt speichern, nur wenn `thr` noch stimmt |
| `/api/attiny/check`, `/program` (`set`) | Chip prüfen, bespielen |
| `/api/wifi` (`ssid`, `pass`), `/api/forget` | WLAN speichern, vergessen (mit Neustart) |

Der ESP32 prüft alle Eingaben selbst und antwortet mit einer Meldung, auf Deutsch oder Englisch je nach `Accept-Language`: 400 = Wert unzulässig oder fehlt, 409 = geht gerade nicht (z. B. noch nichts gelernt), 500 = Speichern fehlgeschlagen, 503 = zu viele Anfragen auf einmal.

`/api/scan` liefert mit GET die gefundenen WLANs und sucht mit POST neu.

**Serielle Ausgabe** (115200 Baud): `<ms>⇥<Pa>` je Messung (Taste `s` schaltet um), `# rate <n>/s` jede Sekunde, `# …` für Meldungen. Die serielle Ausgabe ist immer englisch.

**Meldung `# dropout`** (Aussetzer, höchstens eine pro Sekunde, die Nummer zählt alle): Grund, I²C-Fehlercode (-1 = keine Antwort, 263 = Bus hängt) und die Register des Sensors direkt danach. `ctrl_meas` 0x27 = noch unsere Einstellungen, also Störung auf dem Bus. 0x00 = Standardwert, der Sensor hat neu gestartet. `config` ist in beiden Fällen 0x00.

## ATtiny
8 MHz interner Takt, 3,3 V, Watchdog 250 ms. Der Flash ist beim ATtiny85 zu 41 % belegt, beim ATtiny45 zu 81 %.

**Fuses** (Grundeinstellungen des Chips): Low `0xE2`, High `0xD5`, Extended `0xFF`. Geändert gegenüber dem Auslieferungszustand sind nur: voller Takt statt 1/8, Abschaltung bei Unterspannung (2,7 V) und EEPROM bleibt beim Löschen erhalten.

> **RSTDISBL, DWEN und SPIEN nie ändern.** Sonst lässt sich der Chip nur noch mit einem Hochvolt-Programmer retten. Der Build bricht ab, wenn die Werte das zuließen.

**EEPROM**, geschrieben vom ESP32, Zahlen mit dem niederwertigen Byte zuerst:

| Byte | Inhalt |
|---|---|
| 0 | Formatversion (1) |
| 1–2 | Schwelle in Pa |
| 3–4 | Haltezeit in ms |
| 5–6 | Nachführzeit in s |
| 7 | CRC-8 über Byte 0–6 (Polynom 0x07, Startwert 0xFF) |

**Bespielen:** Kennung lesen, löschen, Firmware und EEPROM schreiben und prüfen, zuletzt die Fuses und der Funktionstest. Bei unbekannter Kennung wird nichts geschrieben, Lock-Bits nie. Der Funktionstest zeigt, dass das Programm läuft und Pin 3 schaltet: Ohne Sensor muss er auf LOW gehen.

## Eingänge mit 5 V
Der Ausgang ist für Eingänge mit **3,3 V** gedacht und darf nicht direkt an 5 V. Arbeitet der Bumper-Eingang mit 5 V, gehört eine Schottky-Diode BAT85 in die Signalleitung, Ring (Kathode) zum BaroBumper. Das ist nicht getestet.

Wie so ein Eingang im Detail aussieht, zeigt das [Beispiel Ardumower PCB 1.4](Ardumower-PCB-1.4.md#technische-daten-des-eingangs).

## Bauen und testen
```
pio run                            # ESP32, baut beide ATtiny-Programme mit
pio run -e attiny85 -e attiny45    # nur ATtiny
pio test -e native                 # Tests am PC
python3 scripts/bilder.py          # SVG-Bilder in docs/bilder neu zeichnen, deutsch und englisch
```

| Ordner | Inhalt |
|---|---|
| `lib/bumper`, `lib/learn` | Auslösen und Lernen, gleich auf ESP32, ATtiny (nur Auslösen) und PC |
| `lib/trial` | Test der Schwelle: zählen, Spitze, Ende ohne Verbindung |
| `lib/profiles` | Gelernte und eigene Werte, aktiver Satz, Prüfung der Eingaben |
| `lib/bmp280_calc`, `lib/isp`, `lib/attiny_image` | Umrechnung, Bespielen, EEPROM und Fuses |
| `src`, `src/attiny` | Firmware für ESP32 und ATtiny |
| `data` | Weboberfläche. Texte stehen dort auf Deutsch, die englischen in `i18n.js` |

Grenzen und Standardwerte stehen nur in `lib/bumper/bumper.h` und `lib/learn/learn.h`.
