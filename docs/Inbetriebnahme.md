# Inbetriebnahme

*English: [Getting started](Getting-started.md)*

Vom leeren ESP32 bis zur ersten Druckkurve auf dem Handy. Gebraucht werden der ESP32, ein USB-Kabel mit Datenleitungen, ein PC und ein Handy.

> [!NOTE]
> Die Bilder zeigen die echte Weboberfläche mit **simulierten Daten**. Aufspielen und Messen laufen auf echter Hardware. Die WLAN-Einrichtung ist noch nicht mit verschiedenen Handys geprüft.

## Schritt 1: Programme auf dem PC vorbereiten
1. [Visual Studio Code](https://code.visualstudio.com/) installieren.
2. In VS Code links auf *Erweiterungen* klicken, **PlatformIO IDE** suchen und installieren. Danach VS Code neu starten.
3. Das Projekt holen: auf der GitHub-Seite *Code → Download ZIP* und entpacken, oder `git clone`.
4. In VS Code *Datei → Ordner öffnen* und den Ordner **BaroBumper** wählen (den mit der Datei `platformio.ini`).

**Nur Linux:** Der eigene Benutzer muss auf den USB-Anschluss zugreifen dürfen. Einmal `sudo usermod -aG dialout $USER` ausführen, dann ab- und wieder anmelden.

## Schritt 2: Aufspielen (flashen)
Es sind **zwei** Teile, beide werden gebraucht:

| Teil | Befehl | In VS Code (Ameisenkopf links → *esp32dev*) |
|---|---|---|
| Firmware: misst und löst aus | `pio run -t upload` | *General → Upload* |
| Weboberfläche: die Seiten fürs Handy | `pio run -t uploadfs` | *Platform → Upload Filesystem Image* |

1. ESP32 per USB an den PC stecken. Der Sensor darf schon angeschlossen sein, muss aber nicht.
2. *Upload* starten. Beim ersten Mal lädt PlatformIO viel aus dem Internet, das dauert deutlich länger als später. Warten, bis **SUCCESS** erscheint.
3. *Upload Filesystem Image* starten und wieder auf **SUCCESS** warten.

Die Befehle in der zweiten Spalte gehen auch im Terminal von VS Code (*Terminal → Neues Terminal*). Ist `pio` dort unbekannt, das Terminal über das PlatformIO-Symbol in der unteren Leiste öffnen.

- **Nach jedem Update beide Teile aufspielen.** Sonst passen Firmware und Weboberfläche nicht zusammen.
- WLAN-Daten und Einstellungen bleiben dabei erhalten.
- Bei Problemen: [Fehlersuche](Fehlersuche.md#aufspielen).

### Kontrolle
In VS Code *General → Monitor* öffnen (oder `pio device monitor`) und am Board **RST** drücken. Es erscheinen Zeilen, die mit `#` beginnen. Sie sind immer englisch, zum Beispiel:
```
# Wi-Fi: no credentials stored
# Hotspot: "BaroBumper" (open) active, IP 192.168.4.1, setup http://192.168.4.1/setup.html
# BMP280 found, normal mode, osrs x1/x1, IIR off, t_sb 0.5 ms
```
Steht dort `BMP280 not found`, fehlt der Sensor oder eine Leitung sitzt falsch. Den Monitor vor dem nächsten Aufspielen schließen, er belegt den Anschluss.

## Schritt 3: Sensor anschließen
USB abziehen und den BMP280 nach [Verdrahtung, Schritt 1](Verdrahtung.md#1-esp32-mit-bmp280) anschließen. Danach USB wieder einstecken. Ab jetzt reicht auch ein USB-Netzteil.

## Schritt 4: WLAN einrichten
Beim ersten Start öffnet der ESP32 ein eigenes WLAN, damit man ihm das Heim-WLAN nennen kann.

| Netz antippen, Passwort eingeben | Gespeichert, der ESP32 startet neu |
|---|---|
| <img src="bilder/web-wlan-einrichten.png" alt="Einrichtungsseite mit Liste der gefundenen WLANs und Passwortfeld" width="300"> | <img src="bilder/web-wlan-gespeichert.png" alt="Meldung nach dem Speichern" width="300"> |

1. Am Handy in den WLAN-Einstellungen **BaroBumper** wählen. Es ist offen, ein Passwort gibt es nicht.
2. Die Einrichtungsseite öffnet sich von selbst. Falls nicht: auf den Hinweis „Im Netzwerk anmelden“ tippen oder im Browser `http://192.168.4.1/setup.html` öffnen.
   Fragt das Handy, ob es ohne Internet verbunden bleiben soll: **Ja**.
3. Das eigene WLAN antippen, Passwort eingeben, *Speichern und neu starten*. Fehlt es in der Liste: *Neu suchen*, oder den Namen eintippen.
4. Das Handy wieder mit dem Heim-WLAN verbinden und **`http://barobumper.local/`** öffnen.

- **Der Name wird nicht gefunden?** Manche Android-Handys kennen `.local` nicht. Dann die IP-Adresse nehmen. Sie steht im Router oder im seriellen Monitor (`# Wi-Fi: connected, IP …`).
- **Nach etwa 15 Sekunden ist der Hotspot wieder da?** Dann war das Passwort falsch oder das WLAN nicht erreichbar. Einfach noch einmal eintragen.
- Der ESP32 kann nur WLAN mit **2,4 GHz**.
- **Ganz ohne Heim-WLAN** geht es auch: im WLAN „BaroBumper“ bleiben und `http://192.168.4.1/` öffnen.

> Der Hotspot ist offen und die Übertragung unverschlüsselt. Solange er läuft, kann jeder in Reichweite mitlesen oder ein WLAN eintragen. Das Einrichten also zu Hause und zügig erledigen.

> [!WARNING]
> Weboberfläche und API haben **keinen Zugriffsschutz**. Jeder im selben Netz kann Werte ändern und den ATtiny bespielen. Daher nur im eigenen Netz nutzen und nicht ins Internet freigeben.

## Schritt 5: Erster Test
<img src="bilder/web-live-frei.png" alt="Live-Ansicht: Zustand frei, Druckkurve mit einem Druck auf den Schlauch" width="300">

1. Oben rechts steht **verbunden**, darunter groß **frei**.
2. *Druck* zeigt den Luftdruck, ungefähr 95 000 bis 103 000 Pa. In den Bergen ist er niedriger.
3. *Messrate* liegt bei etwa 166 pro Sekunde.
4. Leicht auf das Sensorloch pusten: Die Kurve zuckt.
5. Mit Schlauch: drücken, die Anzeige springt auf **ausgelöst**.

Klappt etwas nicht, hilft die [Fehlersuche](Fehlersuche.md). Sonst weiter mit der [Bedienung](Bedienung.md).
