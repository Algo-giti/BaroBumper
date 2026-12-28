# Fehlersuche

*English: [Troubleshooting](Troubleshooting.md)*

Am besten der Reihe nach: Hat der ESP32 Strom? Läuft das WLAN? Ist der Sensor da? Ist der Schlauch dicht? Kommt das Signal am Roboter an?

Viel verrät der serielle Monitor am PC (`pio device monitor`, 115200 Baud). Alle Meldungen beginnen mit `#` und sind englisch. Rauschen die Messwerte zu schnell durch, schaltet die Taste **s** sie aus und wieder ein.

## Aufspielen

**Es wird kein Anschluss gefunden.**
- Anderes USB-Kabel probieren, viele sind reine Ladekabel.
- Windows: Der USB-Chip des Boards heißt **CH9102**. Fehlt im Geräte-Manager ein COM-Anschluss, den Treiber des Herstellers WCH installieren.

**„Permission denied“ (Linux).**
Der Benutzer fehlt in der Gruppe `dialout`, siehe [Inbetriebnahme](Inbetriebnahme.md#schritt-1-programme-auf-dem-pc-vorbereiten).

**„Port is busy“ oder „Zugriff verweigert“.**
Der serielle Monitor ist noch offen. Schließen und neu versuchen.

**Es bleibt bei „Connecting …“ stehen.**
Beim Verbinden **IO0 kurz mit GND** verbinden und **RST** drücken, danach IO0 wieder lösen. Das Board hat dafür keinen eigenen Knopf.

**Der Build bricht beim ATtiny ab.**
Beim Bauen für den ESP32 werden die ATtiny-Programme mitgebaut. Dafür lädt PlatformIO beim ersten Mal weitere Pakete, also Internet prüfen und neu starten.

## WLAN und Weboberfläche

**Das WLAN „BaroBumper“ erscheint nicht.**
- Ist ein Heim-WLAN gespeichert und erreichbar, öffnet sich der Hotspot nicht. Dann `http://barobumper.local/` im Heim-WLAN öffnen.
- Sonst kann es nach dem Einschalten bis zu 20 Sekunden dauern.

**Der ESP32 kommt nicht ins Heim-WLAN.**
- Passwort noch einmal eingeben, mit *Passwort anzeigen* prüfen.
- Der ESP32 kann nur **2,4 GHz**. Reine 5-GHz-Netze sieht er nicht.
- Näher an den Router gehen. Schlechter als etwa −80 dBm ist zu schwach.

**`barobumper.local` geht nicht.**
Die IP-Adresse verwenden (Router oder serieller Monitor). Das Handy muss im selben WLAN sein, nicht im Gast-WLAN.

**Der Browser zeigt „Dateisystem fehlt“.**
Die Weboberfläche wurde nicht aufgespielt: `pio run -t uploadfs`.

**Die Seite sieht falsch aus oder zeigt nichts an.**
Nach einem Update beide Teile aufspielen (`upload` **und** `uploadfs`), dann die Seite neu laden.

**Oben rechts steht „getrennt“.**
Die Seite verbindet sich jede Sekunde neu. Bleibt es dabei: Strom und WLAN prüfen. Messen und Auslösen laufen auf dem ESP32 auch ohne WLAN weiter.

## Sensor

**„Sensorfehler“ oder im Monitor `BMP280 not found`.**
1. USB abziehen und jede Leitung mit dem [Bild](Verdrahtung.md#1-esp32-mit-bmp280) vergleichen. Häufigster Fehler: Der Aufdruck steht auf der Rückseite, von vorn ist die Reihenfolge umgekehrt.
2. SDA und SCL vertauscht? SDA an IO21, SCL an IO22.
3. Lötstellen prüfen. Kalte Lötstellen sind matt und bröselig.
4. USB einstecken und am Sensor messen: zwischen VCC und GND etwa 3,3 V.
5. Wird der Sensor weiter nicht gefunden: am Modul **CSB mit VCC** und **SDO mit GND** verbinden. Normalerweise bleiben beide frei.

**Im Monitor steht `# dropout` mit `the sensor has restarted` oder `# first attempt: I2C error`.**
Der Sensor verliert kurz seine Versorgung. Meist hat **GND am Sensor** keinen richtigen Kontakt: Er läuft dann nur über die Datenleitungen mit und fällt aus, sobald diese kurz ruhen.
1. USB abziehen. Widerstand zwischen dem GND-Pin **direkt am Sensormodul** und GND am ESP32 messen: unter 1 Ω. Dabei am Kabel wackeln.
2. Dasselbe für VCC und 3.3V.
3. Schlechte Stelle nachlöten oder Kabel tauschen.

Die Aussetzer werden zwar überbrückt, einzelne Messwerte können aber falsch sein. Die Ursache deshalb immer beheben.

**Der Fehler kommt nur manchmal.**
Wackelkontakt oder zu lange Leitungen. Kürzen, neu löten, bewegen und dabei die Anzeige beobachten.

## Schlauch und Messwerte

**Beim Drücken steigt der Druck kaum.**
- Undicht: Schlauch drücken und halten. Sinkt die Kurve dabei ab, entweicht Luft. Zuerst die Klebestelle an den Kabeln, dann die gedruckten Wände mit etwas Seifenwasser prüfen. **Vorher den Sensor stromlos machen und trocken halten.**
- Luftraum zu groß oder Schlauch zu hart.
- Der Schlauch ist geknickt, dahinter kommt nichts mehr an.

**Löst ohne Berührung aus.**
- Schwelle zu klein: neu [lernen](Bedienung.md#lernen) oder unter [Eigene](Bedienung.md#gelernt-und-eigene) erhöhen. Prüfen, welcher Satz aktiv ist.
- In der Sonne: Nachführzeit kleiner stellen.
- Der Schlauch wird beim Fahren gequetscht oder schlägt an.

**Geänderte Werte wirken nicht.**
- Steht unter der Tabelle „Nicht gespeichert“? Dann *Übernehmen* antippen.
- Ist *Eigene* aktiv? Handeingaben gelten nur für diese Spalte.
- Läuft gerade ein [Test](Bedienung.md#testen)? Dann gilt solange die Testschwelle.

**Bleibt dauernd „ausgelöst“, obwohl nichts drückt.**
Während der Auslösung steht der Nullpunkt still, damit ein gedrückter Schlauch nicht als frei gilt. Hat eine schnelle Erwärmung ausgelöst, bleibt es deshalb dabei. *Nullpunkt neu setzen* antippen oder neu starten, der Schlauch darf dabei nicht gedrückt sein. Beim ATtiny hilft Aus- und Einschalten.

**War der Schlauch beim Einschalten gedrückt?**
Dann stimmt der Nullpunkt nicht. Loslassen und neu starten.

**Langsames Andrücken wird nicht erkannt.**
Nachführzeit größer stellen, siehe [Einstellungen](Bedienung.md#nachführzeit-des-nullpunkts-standard-10-s-erlaubt-5-bis-3600-s).

## Lernen und ATtiny
Die Meldungen sind dort erklärt: [Lernen](Bedienung.md#lernen), [ATtiny bespielen](ATtiny.md#wenn-es-nicht-klappt).

**Der bespielte ATtiny meldet im Roboter dauernd „ausgelöst“.**
1. Bekommt er 3,3 V? Zwischen Pin 8 und Pin 4 messen.
2. Hängt der BMP280 richtig dran? SDA an Pin 5, SCL an Pin 7. Hilft das nicht, CSB mit VCC und SDO mit GND verbinden.
3. Pull-ups prüfen: stromlos zwischen VCC und SDA sowie VCC und SCL messen. Das Modul hat eigene, erwartet sind je etwa 10 kΩ.
4. Neu bespielen.

## Am Roboter

**Der Roboter reagiert nicht.**
1. Zeigt die Weboberfläche beim Drücken „ausgelöst“? Wenn nein, liegt es an Schlauch oder Schwelle.
2. Ist die **Masse** verbunden (GND an GND des Roboters)?
3. Spannung am Signal-Pin gegen Masse messen: frei etwa 3,3 V, ausgelöst nahe 0 V.
4. Ist der Bumper in der Steuerung eingeschaltet?
5. Manche Steuerungen ignorieren den Bumper kurz nach dem Losfahren absichtlich.

**Der Roboter sieht den Bumper dauernd gedrückt.**
Den Stecker am Bumper-Eingang abziehen (vorher ausschalten). Ist es dann weg, liegt es am BaroBumper: Sensorfehler, siehe oben. Bleibt es, liegt es an der Steuerung oder ihrer Konfiguration.
