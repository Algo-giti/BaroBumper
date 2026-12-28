# Einbau im Roboter

*English: [Installation](Installation.md)*

Gilt für jeden Roboter mit einem Bumper-Eingang für einen Schalter nach Masse. Die Einzelheiten für eine bestimmte Steuerung zeigt das Beispiel [Ardumower PCB 1.4](Ardumower-PCB-1.4.md).

> [!CAUTION]
> **Verletzungsgefahr.** Vor allen Arbeiten den Roboter ausschalten und den Akku trennen. Bei Mährobotern für alle Tests die **Messer abnehmen**. Der BaroBumper ist ein Bastelprojekt, **keine zertifizierte Sicherheitseinrichtung** und kein Ersatz für die Schutzeinrichtungen des Roboters, etwa den Stopp-Knopf.

> [!NOTE]
> **Mit fertigem Schlauch und am Roboter ausprobiert ist diese Anleitung noch nicht.**

## 1. Schlauch und Halter
- Der **Schlauch** ist aus weichem **TPU 75A** gedruckt und innen hohl, der **Halter** dahinter aus festem **PETG**. Die Form richtet sich nach dem Roboter. Druckdateien folgen noch.
- Der Schlauch gehört außen an den Roboter, dorthin, wo er zuerst anstößt.
- Bis auf die Öffnung für den Sensor muss er rundum luftdicht sein. Gedruckte Wände sind das oft nicht ganz, dann mehr Wandlinien drucken.
- Der Halter gibt dem Schlauch die feste Fläche, gegen die er eingedrückt wird. Er darf ihn aber nicht schon in Ruhe quetschen.

## 2. Sensor einkleben
- Der BMP280 sitzt in einer Aussparung, die mit dem Luftraum im Schlauch verbunden ist. Das kleine Loch im Sensor muss frei bleiben.
- **Den Luftraum klein halten:** In einem großen Raum verteilt sich der Druck und das Signal wird schwächer.
- Den Sensor mit **Heißkleber** einkleben und die Öffnung damit abdichten.

> [!TIP]
> **Knifflig ist die Dichtheit an den Kabeln.** Zwischen eng liegenden Adern bleiben leicht feine Kanäle, durch die Luft entweicht. Die Adern deshalb einzeln auffächern und jede rundum in Kleber einbetten. **2K-Silikon** ist wohl auch eine Möglichkeit, hier aber noch nicht ausprobiert. Essigvernetzendes Silikon nicht verwenden, es greift Metall an.

**Dichtheit prüfen** (Reiter *Live*, ESP32 mit eingeklebtem Sensor): Schlauch drücken und einige Sekunden halten.
- **Dicht:** Der Druck bleibt oben und geht beim Loslassen auf den alten Wert zurück.
- **Undicht:** Der Druck sinkt, während man noch drückt, und fällt beim Loslassen unter den alten Wert.

## 3. Lernen und bespielen
Mit fertig montiertem Schlauch die Schwelle [lernen](Bedienung.md#lernen), dann den [ATtiny bespielen](ATtiny.md). Erst danach kommt die Elektronik in den Roboter.

## 3,3-V-Versorgung
ATtiny und BMP280 brauchen zusammen etwa **5 mA bei 3,3 V**. Der Bumper-Eingang selbst liefert das nicht: Über seinen Pull-up kommt meist weit weniger als 1 mA.

- Die Steuerung hat einen 3,3-V-Ausgang: Prüfen, ob er 5 mA zusätzlich verträgt.
- Es gibt nur 5 V oder Akkuspannung: einen kleinen 3,3-V-Regler dazwischen, passend zur Eingangsspannung.
- **Nie 5 V direkt** an den BMP280 legen.
- Die Masse muss dieselbe sein wie am Bumper-Eingang.

Zum Testen geht der **ESP32 mit USB-Powerbank**. Für ihn ist später eine [3,3-V-Stiftleiste](Verdrahtung.md#stromversorgung-33-v-später-statt-usb) vorgesehen. Er braucht mit WLAN deutlich mehr Strom als der ATtiny. **Nie zusammen mit USB anschließen, nur 3,3 V, keine 5 V.**

## 4. Am Bumper-Eingang anschließen
1. **Vorher messen**, wie unter [Verdrahtung, Schritt 3](Verdrahtung.md#3-esp32-am-bumper-eingang) beschrieben: Signal gegen Masse etwa 3,3 V.
2. Roboter ausschalten.
3. Verbinden:

| Roboter | ATtiny | ESP32 |
|---|---|---|
| GND | Pin 4 | GND |
| Bumper-Eingang (Signal) | Pin 3 | IO17 |

Gibt es getrennte Eingänge für links und rechts, den Ausgang nur an **einen** legen. Soll jede Seite einzeln erkannt werden, braucht man zwei komplette Aufbauten: je Schlauch, Sensor und Chip.

## 5. Steuerung einstellen
Der Bumper muss in der Steuerung eingeschaltet sein. Der BaroBumper verhält sich wie ein **Schalter nach Masse**, der beim Drücken schließt: gedrückt = LOW. Umgekehrt (invertiert) werden muss dafür nichts.

Manche Steuerungen ignorieren den Bumper kurz nach dem Losfahren. Das ist meist gewollt.

## 6. Test vor dem ersten Einsatz
Messer abgenommen (falls vorhanden), Roboter aufgebockt oder auf freier Fläche:
1. Einschalten, den Schlauch dabei nicht berühren.
2. Während der Fahrt an mehreren Stellen auf den Schlauch drücken, auch an beiden Enden. Der Roboter muss jedes Mal reagieren.
3. Den **Sensor abziehen**: Der Roboter muss „Bumper gedrückt“ sehen und darf nicht normal weiterfahren.
4. Eine Runde in der Sonne und eine über unebenen Boden. Löst er ohne Hindernis aus, siehe [Einstellungen](Bedienung.md#einstellungen).

> **Ohne Strom keine Meldung:** Fällt nur die Versorgung des BaroBumpers aus, wird der Eingang nicht mehr sicher nach Masse gezogen. Der Roboter kann dann „frei“ sehen, obwohl der Bumper tot ist. Deshalb die Stecker gut sichern und Schritt 2 regelmäßig wiederholen.
