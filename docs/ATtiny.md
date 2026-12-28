# ATtiny bespielen

*English: [Programming the ATtiny](ATtiny-en.md)*

Der ATtiny ist ein kleiner Chip mit acht Beinchen. Er übernimmt im Roboter die Arbeit des ESP32: gleicher Sensor, gleiche Regeln, gleicher Ausgang, nur ohne WLAN. Der ESP32 schreibt das Programm und die Einstellungen hinein. Ein Programmiergerät braucht man nicht.

> [!NOTE]
> Mit einem echten ATtiny85-20PU getestet: Leerer Sockel wird gemeldet, der Chip wird erkannt und bespielt, danach liegen am Sockel 0 V. **Noch nicht getestet:** ATtiny45, falsch herum eingesetzter Chip und der ATtiny ohne ESP32. Bilder mit simulierten Daten.

## Vorher
1. Den Sockel nach [Verdrahtung, Schritt 2](Verdrahtung.md#2-esp32-mit-attiny-sockel) anschließen.
2. Die Schwelle [lernen](Bedienung.md#lernen). Der ATtiny bekommt wahlweise die gelernten oder die eigenen Werte, siehe [Gelernt und Eigene](Bedienung.md#gelernt-und-eigene). Wurde noch nicht gelernt, fragt die Seite nach.

## Bespielen

| 1. Chip einsetzen | 2. Läuft, etwa 4 Sekunden | 3. Fertig |
|---|---|---|
| <img src="bilder/web-attiny-start.png" alt="Reiter ATtiny vor dem Bespielen mit Bild des Sockels" width="250"> | <img src="bilder/web-attiny-laeuft.png" alt="Firmware wird geschrieben" width="250"> | <img src="bilder/web-attiny-fertig.png" alt="ATtiny85 ist fertig" width="250"> |

1. Den Chip in den Sockel stecken: Der **Punkt (Pin 1)** gehört an die Seite mit der Leitung zu **IO26**. Neue Chips haben gespreizte Beinchen, vorsichtig etwas zusammenbiegen.
2. Auf der Weboberfläche den Reiter **ATtiny** öffnen und **Gelernt** oder **Eigene** wählen. Vorgewählt ist der Satz, der auf dem ESP32 aktiv ist. Darunter stehen genau die Werte, die in den Chip geschrieben werden.
3. Optional *Chip prüfen*: liest nur, welcher Chip steckt, und schreibt nichts.
4. **Bespielen** antippen und warten. Chip nicht herausnehmen.
5. Steht dort **„ist fertig“**, den Chip herausnehmen und markieren.

Der ESP32 prüft alles, was er schreibt, und testet am Ende, ob der Chip läuft. Der Sockel hat nur während des Vorgangs Strom, danach darf der Chip jederzeit heraus.

**Werte geändert?** Einfach neu bespielen, so oft wie nötig. Der ATtiny im Roboter übernimmt Änderungen am ESP32 nicht von selbst.

## Wenn es nicht klappt

<img src="bilder/web-attiny-falschherum.png" alt="Fehlermeldung: Chip falsch herum?" width="250">

| Meldung | Bedeutung und Abhilfe |
|---|---|
| **Chip falsch herum?** | Die Spannung am Sockel bricht ein. Punkt = Pin 1 prüfen, sonst nach einem Kurzschluss suchen. Der ESP32 schaltet zuerst nur wenige Milliampere ein, um den Chip zu schonen. |
| **Kein Chip gefunden** | Der Chip fehlt, steckt falsch herum oder ein Beinchen hat keinen Kontakt. Leitungen an Pin 1, 5, 6 und 7 prüfen. |
| **Falscher Chip** | Es gehen nur ATtiny85 und ATtiny45. Es wurde nichts geschrieben. |
| **Prüfen fehlgeschlagen** | Zurückgelesen wurde etwas anderes als geschrieben. Sitz, Leitungen und 100 nF prüfen, neu bespielen. Den Chip so nicht einbauen. |
| **Funktionstest nicht bestanden** | Leitung von Pin 3 zu IO16 prüfen, neu bespielen. |

Nach einem Abbruch oder Stromausfall einfach neu bespielen.

## So verhält sich der Chip im Roboter
- **Beim Einschalten** meldet er kurz „ausgelöst“, bis der Nullpunkt steht (etwa 0,2 s). Der Schlauch darf dabei nicht gedrückt sein.
- **Sensor fehlt oder Leitung ab:** Er meldet dauerhaft „ausgelöst“ und sucht den Sensor laufend neu. Aussetzer unter 0,1 s überbrückt er.
- **Keine gültigen Werte im Chip:** ebenfalls dauerhaft „ausgelöst“. Neu bespielen.
- **Programm hängt:** Der Chip startet sich nach etwa 0,25 s selbst neu.

Weiter: [Einbau im Roboter](Einbau.md). Einzelheiten zu Fuses und Speicher stehen unter [Technik](Technik.md#attiny).
