# Bedienung

*English: [Operation](Operation.md)*

Die Weboberfläche läuft auf dem ESP32. Eine App oder Internet braucht man nicht, nur einen Browser: **`http://barobumper.local/`** oder die IP-Adresse. Hell oder dunkel richtet sich nach dem Handy.

**Sprache:** Deutsch, wenn der Browser auf Deutsch steht, sonst Englisch. Der Knopf oben rechts schaltet um. Der Browser merkt sich die Wahl, für `barobumper.local` und die IP-Adresse getrennt.

*Alle Bilder mit simulierten Daten. Die Standardwerte sind geschätzt, Messungen am echten Schlauch stehen noch aus.*

| Reiter | Wofür |
|---|---|
| [Live](#live) | Druckkurve, Zustand und [Einstellungen](#einstellungen) |
| [Lernen](#lernen) | Schwelle durch Drücken finden und [testen](#testen) |
| ATtiny | Chip für den Roboter bespielen, siehe [ATtiny bespielen](ATtiny.md) |

## Live

| Frei | Ausgelöst | Sensorfehler |
|---|---|---|
| <img src="bilder/web-live-frei.png" alt="Zustand frei, grün" width="250"> | <img src="bilder/web-live-ausgeloest.png" alt="Zustand ausgelöst, rot" width="250"> | <img src="bilder/web-live-sensorfehler.png" alt="Zustand Sensorfehler, braun" width="250"> |

- **frei** (grün): Nichts drückt. Der Roboter sieht einen offenen Schalter.
- **ausgelöst** (rot): Der Schlauch ist gedrückt. Der Roboter sieht einen gedrückten Schalter.
- **Sensorfehler** (braun): Seit mindestens 0,1 s kommen keine gültigen Messwerte. Zur Sicherheit wird ebenfalls „ausgelöst“ gemeldet.

**Die Kurve** zeigt die letzten 10 Sekunden:
- **blau:** gemessener Druck
- **grün gestrichelt:** Nullpunkt, also der Druck in Ruhe
- **rot gestrichelt:** Schwelle. Steigt Blau über Rot, wird ausgelöst.

**Darüber und darunter:**
- *Spanne 10 s*: Unterschied zwischen höchstem und niedrigstem Druck. In Ruhe ist das ungefähr das Rauschen.
- *Anhalten* friert die Kurve ein. Gemessen wird weiter.
- *WLAN vergessen* löscht die WLAN-Daten. Danach öffnet sich wieder der Hotspot.

## Einstellungen
Im Reiter *Live* unter der Kurve.

| Alles gespeichert | Etwas geändert | Gespeichert, aber nicht aktiv |
|---|---|---|
| <img src="bilder/web-einstellungen.png" alt="Schwelle, Haltezeit und Nachführzeit, Spalten Gelernt und Eigene, neben jedem eigenen Wert die Tasten Minus und Plus" width="250"> | <img src="bilder/web-einstellungen-geaendert.png" alt="Schwelle geändert, darunter Nicht gespeichert mit den Knöpfen Übernehmen und Verwerfen" width="250"> | <img src="bilder/web-einstellungen-inaktiv.png" alt="Gelernt ist aktiv, Meldung Gespeichert, aber nicht aktiv, mit dem Knopf Eigene aktivieren" width="250"> |

**Umschalten:** Oben *Gelernt* oder *Eigene* antippen. Die farbige Spalte ist aktiv, nach ihr löst der ESP32 aus. Das gilt sofort und auch nach einem Neustart.

**Ändern:** In der Spalte *Eigene* mit **−** und **+**, gedrückt halten zählt weiter. Oder die Zahl antippen und eintippen.

| Wert | Schritt je Tastendruck |
|---|---|
| Schwelle | 10 Pa |
| Haltezeit | 50 ms |
| Nachführzeit | 1 s |

Solange **„Nicht gespeichert“** darunter steht, gilt noch der alte Wert.
- *Übernehmen* (oder Enter) speichert.
  - Ist *Eigene* aktiv, steht dort „Gilt ab sofort“.
  - Ist *Gelernt* aktiv, steht dort **„Gespeichert, aber nicht aktiv“**. Mit *Eigene aktivieren* gelten die Werte.
- *Verwerfen* holt die gespeicherten Werte zurück.
- Unzulässige Werte werden mit einer Meldung abgelehnt.

Das **?** neben jedem Namen klappt eine kurze Erklärung auf. Beim ATtiny ändert sich nichts, bis er neu bespielt wird.

### Gelernt und Eigene
Der BaroBumper merkt sich zwei getrennte Sätze mit je drei Werten:

| Satz | Wer ändert ihn |
|---|---|
| **Gelernt** | nur das [Lernen](#lernen). Es findet die Schwelle, Haltezeit und Nachführzeit stehen auf Standard. |
| **Eigene** | nur Eingaben von Hand |

*Gelernt* ist erst wählbar, wenn einmal gelernt wurde. Andere Haltezeit zur gelernten Schwelle: *Gelernte Werte in Eigene kopieren*, dort ändern, übernehmen und *Eigene* aktivieren. Die gelernten Werte bleiben dabei erhalten.

Nach einem Update von einer älteren Version stehen die bisherigen Werte unter *Eigene* und bleiben aktiv, auch wenn sie einmal gelernt wurden. *Gelernt* ist bis zum nächsten Lernen leer.

Drei Werte bestimmen, wann der Bumper auslöst. Empfehlung: Die Schwelle [lernen](#lernen) und *Gelernt* aktivieren, die anderen beiden stehen dann auf Standard.

### Schwelle (Standard 100 Pa, erlaubt 20 bis 5000 Pa)
So weit muss der Druck über den Nullpunkt steigen, damit ausgelöst wird.

| | Was passiert in der Praxis |
|---|---|
| **Klein**, z. B. 30 Pa | Schon eine leichte Berührung löst aus. Dafür kann der Roboter auch ohne Hindernis stoppen: durch hohes Gras, Holpern oder Vibrationen. |
| **Groß**, z. B. 1000 Pa | Nur ein kräftiger Stoß löst aus. Der Roboter schiebt leichte Hindernisse vor sich her und drückt stärker, bevor er stoppt. |
| **Falsch gewählt erkennt man so** | Löst ohne Berührung aus → größer. Löst erst aus, wenn der Roboter schon schiebt → kleiner. |

Wieder frei wird es erst unter der **halben** Schwelle. So flattert der Ausgang nicht, wenn der Druck genau an der Grenze liegt.

### Haltezeit (Standard 200 ms, erlaubt 0 bis 5000 ms)
So lange bleibt mindestens „ausgelöst“, auch wenn der Stoß kürzer war. 1000 ms sind eine Sekunde.

| | Was passiert in der Praxis |
|---|---|
| **Klein**, z. B. 0 ms | Der Bumper ist nach dem Loslassen sofort wieder frei. Einen sehr kurzen Stoß kann der Roboter aber übersehen. |
| **Groß**, z. B. 2000 ms | Auch der kürzeste Stoß wird sicher bemerkt. Dafür meldet der Bumper noch 2 Sekunden „ausgelöst“, obwohl der Roboter schon frei steht. |
| **Falsch gewählt erkennt man so** | Der Roboter reagiert manchmal nicht auf kurze Stöße → größer. Er gilt nach dem Zurückfahren noch als blockiert → kleiner. |

Bleibt der Schlauch gedrückt, bleibt es ausgelöst, egal wie die Haltezeit steht.

### Nachführzeit des Nullpunkts (Standard 10 s, erlaubt 5 bis 3600 s)
Der Druck im Schlauch ändert sich auch ohne Stoß: Die Sonne wärmt ihn, das Wetter wechselt, etwas Luft entweicht. Der Nullpunkt läuft solchen langsamen Änderungen hinterher. Die Nachführzeit sagt, wie träge.

| | Was passiert in der Praxis |
|---|---|
| **Klein**, z. B. 5 s | Sonne und Wetter werden schnell ausgeglichen. Fährt der Roboter aber ganz langsam gegen etwas, hält der BaroBumper das für Wetter und löst nicht aus. |
| **Groß**, z. B. 300 s | Auch langsames Andrücken wird erkannt. Fährt der Roboter aus dem Schatten in die Sonne, kann er ohne Hindernis auslösen. |
| **Falsch gewählt erkennt man so** | Löst in der Sonne von selbst aus → kleiner. Langsames Andrücken wird nicht erkannt → größer. |

Zur Vorstellung, gerechnet für einen starren, dichten Schlauch und 100 Pa Schwelle: 1 °C mehr bringt etwa 340 Pa. Mit 10 s Nachführzeit löst eine Erwärmung ab etwa 2 °C pro Minute aus, mit 60 s schon ab etwa 0,3 °C pro Minute. Ein weicher Schlauch dehnt sich etwas, die echten Werte müssen noch gemessen werden.

### Selten gebraucht
Diese Knöpfe stehen getrennt unter der Tabelle:
- **Gelernte Werte in Eigene kopieren**: überschreibt alle drei eigenen Werte, nach einer Rückfrage.
- **Eigene auf Standardwerte**: setzt alle drei eigenen Werte zurück. *Gelernt* bleibt unverändert.
- **Nullpunkt neu setzen**: nimmt den aktuellen Druck als Ruhedruck. Der Schlauch darf dabei nicht gedrückt sein. Hilft, wenn nach schneller Erwärmung dauernd „ausgelöst“ steht.
- **Serielle Ausgabe je Messung**: schreibt jeden Messwert auf den USB-Anschluss, zum Aufzeichnen am PC.

## Lernen
Der einfachste Weg zur passenden Schwelle. Der Schlauch muss mit eingeklebtem Sensor fertig und dicht sein, am besten schon am Roboter befestigt.

Die Seite führt durch vier Schritte und zeigt immer nur den aktuellen.

### Schritt 1 und 2: Aufnehmen

| Schritt 1 | Schritt 2: Hände weg | Schritt 2: Drücken |
|---|---|---|
| <img src="bilder/web-lernen-start.png" alt="Schritt 1 von 4: Anzahl der Drücke wählen, Start" width="250"> | <img src="bilder/web-lernen-ruhe.png" alt="Schritt 2 von 4: Nicht berühren, noch 4 Sekunden" width="250"> | <img src="bilder/web-lernen-druck.png" alt="Schritt 2 von 4: Druck 2 von 3, jetzt drücken" width="250"> |

1. Wählen, **wie oft** gedrückt wird (1 bis 8), dann *Start*. Drei bis fünf sind sinnvoll.
2. Den Schlauch **5 Sekunden nicht berühren**. Gemessen werden Nullpunkt und Rauschen.
3. Bei **„jetzt drücken“** drücken, bei **„loslassen“** loslassen. Jedes Mal an einer anderen Stelle, auch ganz am Ende des Schlauchs. **So leicht drücken, wie der Bumper gerade noch auslösen soll.** Wer kräftig drückt, bekommt einen Bumper, der nur auf kräftige Stöße reagiert.

Die Kurve darunter zeigt die letzten 20 Sekunden mit dem Nullpunkt (grün). Jeder erkannte Druck bekommt an seiner Spitze einen Punkt mit seiner Nummer.

### Schritt 3: Auswählen und Schwelle einstellen

| Alle Drücke lösen aus | Einer löst nicht aus |
|---|---|
| <img src="bilder/web-lernen-fertig.png" alt="Schritt 3 von 4: drei Drücke mit Balken und roter Linie, Schwelle 204 Pa" width="250"> | <img src="bilder/web-lernen-warnung.png" alt="Schwelle 380 Pa, Druck 2 löst nicht aus, Warnung darunter" width="250"> |

Jeder Druck hat einen Balken. Die **rote Linie ist die Schwelle**: Reicht der Balken bis zur Linie, steht daneben „löst aus“, sonst „löst nicht aus“. Ist ein Druck misslungen:
- **Haken weg**: Er zählt nicht mit, bleibt aber in der Liste.
- **Wiederholen** nimmt genau diesen Druck neu auf: 1 Sekunde nicht berühren, dann drücken. Danach geht es hier weiter. Klappt es nicht, bleibt der alte Wert.
- **Löschen** entfernt ihn. Mit *Wiederholen* lässt sich der leere Platz neu füllen.

**Schwelle:** mit dem Regler oder mit − und + (10 Pa je Druck) einstellen.
- Anfangs steht sie auf dem **halben Mittelwert** der Drücke mit Haken. Möglich sind 20 bis 200 % davon, der Prozentwert steht klein darunter.
- Nach links löst schon leichtes Berühren aus, nach rechts erst ein kräftiger Stoß.
- Ist sie einmal von Hand eingestellt, bleibt sie auch beim Ändern der Haken stehen, soweit der Bereich das zulässt.
- Weit nach links geht es nur, bis das Rauschen stören würde. Mehr als 5000 Pa gehen nie.
- Würde ein Druck mit Haken nicht auslösen, erscheint eine Warnung. Weiter geht es trotzdem.

*Druckkurve* ganz unten klappt den aufgenommenen Verlauf auf.

Weiter mit *Testen*. *Ohne Test übernehmen* geht auch. *Neu beginnen* verwirft nach einer Rückfrage alle Drücke.

### Testen
In Schritt 4 gilt die neue Schwelle sofort, aber **nur vorläufig**. Gespeichert ist noch nichts. Der Ausgang verhält sich genau wie im Betrieb.

| Schritt 4: Test | Nach dem Übernehmen |
|---|---|
| <img src="bilder/web-lernen-test.png" alt="Schritt 4 von 4: ausgelöst, darunter Druckkurve mit Schwellenlinie und roten Punkten, Regler für die Schwelle, letzter Druck, 2-mal ausgelöst und Knopf Zurücksetzen" width="250"> | <img src="bilder/web-lernen-gespeichert.png" alt="Schwelle 204 Pa ist unter Gelernt gespeichert, aber nicht aktiv, Knopf Gelernt aktivieren" width="250"> |

- Oben steht **ausgelöst** (rot) oder **frei** (grün).
- **Die Kurve** zeigt die letzten 20 Sekunden: blau der Druck, grün der Nullpunkt, rot die Schwelle. Ein **roter Punkt** markiert jede Auslösung.
- **Schwelle ändern:** mit Regler, − oder +. Das wirkt sofort, die rote Linie wandert mit, auch über die schon gezeigten Drücke. So sieht man gleich, welche davon jetzt auslösen würden. Die roten Punkte bleiben, wo wirklich ausgelöst wurde.
- *Letzter Druck*: wie stark zuletzt gedrückt wurde, auch wenn es nicht gereicht hat.
- *Ausgelöst*: wie oft seit dem Start des Tests ausgelöst wurde. Den Roboter ruhig einmal schieben oder rütteln: Der Zähler darf dabei nicht steigen.
- **Zurücksetzen** stellt Zähler und *Letzter Druck* auf null. Test, Schwelle und Kurve laufen unverändert weiter.

**Übernehmen** speichert die Schwelle unter [Gelernt](#gelernt-und-eigene), die eigenen Werte bleiben unverändert. Ist noch *Eigene* aktiv, fragt die Seite nach. Erst mit **Gelernt aktivieren** löst der ESP32 dauerhaft nach der gelernten Schwelle aus.

**Zurück** beendet den Test und führt zu Schritt 3, es gelten wieder die vorherigen Werte. Das passiert auch von selbst, wenn **60 Sekunden lang keine Seite verbunden** war, zum Beispiel weil das Handy aus ist. Ein Neustart beendet den Test ebenfalls, dabei gehen auch die aufgenommenen Drücke verloren.

### Meldungen

| Meldung | Was tun |
|---|---|
| **Zu unruhig** | Der Druck schwankte in den 5 s um mehr als 40 Pa. Nichts berühren, Roboter ruhig stehen lassen, *Nochmal*. |
| **Weniger geht nicht** | Die Schwelle ist so klein, wie es das Rauschen erlaubt. Ist das noch zu unempfindlich: prüfen, ob alles [dicht](Fehlersuche.md#schlauch-und-messwerte) ist. |
| **Kein Druck ausgewählt** | Mindestens einen Haken setzen, sonst gibt es keine Schwelle zum Testen oder Übernehmen. |
| **Zeit abgelaufen** | 60 s lang wurde kein Druck erkannt oder nicht losgelassen. *Nochmal*, etwas kräftiger drücken. |
| **Sensorfehler** | Verkabelung prüfen, siehe [Fehlersuche](Fehlersuche.md#sensor). |

Während des Lernens arbeitet der Bumper mit den aktiven Werten weiter und löst beim Drücken auch aus.

Weiter: [ATtiny bespielen](ATtiny.md) oder [Einbau im Roboter](Einbau.md)
