# SPDX-FileCopyrightText: 2026 algo-giti
# SPDX-License-Identifier: GPL-3.0-or-later
"""English texts of the pictures drawn by bilder.py: German text -> English text."""

EN = {
    # parts and pins
    "3,3 V": "3.3 V",
    "GND (Masse)": "GND (ground)",
    "Masse": "ground",
    "Legende": "Legend",
    "Stand": "Status",
    "Modul GY-BM E/P 280": "module GY-BM E/P 280",
    "IC-Sockel DIP-8": "IC socket DIP-8",
    "ATtiny-Sockel DIP-8": "ATtiny socket DIP-8",
    "gelber Punkt = Pin 1": "yellow dot = pin 1",
    "Kondensator 100 nF (Aufdruck 104)": "100 nF capacitor (marked 104)",
    "Polung egal, dicht am Chip": "either way round, close to the chip",
    "Polung egal, dicht am Sockel": "either way round, close to the socket",
    "Robotersteuerung": "Robot controller",
    "Bumper-Eingang": "Bumper input",
    "für einen Schalter nach Masse": "for a switch to ground",
    "eckiges Lötauge = Pin 1": "square pad = pin 1",
    "Bumper rechts": "Bumper right",
    "Bumper links": "Bumper left",
    "P11 „Bumper“": "P11 “Bumper”",
    "USB-Powerbank": "USB power bank",
    "3,3-V-Versorgung": "3.3 V supply",
    "vom Roboter": "from the robot",
    "zusammen etwa 5 mA": "about 5 mA in total",

    # esp32-pins
    "D1 mini ESP32: diese Pins werden benutzt": "D1 mini ESP32: these pins are used",
    "von oben: Bauteilseite, Antenne oben. Der Aufdruck steht auf der Rückseite, dort ist alles seitenverkehrt.":
        "from above: component side, antenna up. The pin names are printed on the back, where everything is mirrored.",
    "Sockel Pin 1 (Reset)": "socket pin 1 (reset)",
    "Sockel Pin 3 (Test)": "socket pin 3 (test)",
    "Sockel Pin 5 (MOSI)": "socket pin 5 (MOSI)",
    "Sockel Pin 6 (MISO)": "socket pin 6 (MISO)",
    "Sockel Pin 7 (SCK)": "socket pin 7 (SCK)",
    "Sockel Pin 8 (Strom)": "socket pin 8 (power)",
    "Ausgang zum Roboter": "output to the robot",
    "Masse für alles": "ground for everything",
    "VCC ist der 5-V-Pin (vom USB). Den BMP280 dort nie anschließen.": "VCC is the 5 V pin (from USB). Never connect the BMP280 there.",

    # esp32-bmp280
    "ESP32 mit BMP280": "ESP32 with BMP280",
    "beide Teile von oben (Bauteilseite), Pins in echter Lage": "both parts from above (component side), pins in their real position",
    "Rot: nur an 3.3V, nie an VCC. VCC am ESP32 führt 5 V und kann den Sensor zerstören.":
        "Red: only to 3.3V, never to VCC. VCC on the ESP32 carries 5 V and can destroy the sensor.",
    "Der Aufdruck steht bei beiden Teilen auf der Rückseite, dort ist die Reihenfolge seitenverkehrt.":
        "Both parts have their pin names on the back, where the order is mirrored.",

    # esp32-attiny-sockel
    "ESP32 mit Sockel zum Bespielen des ATtiny": "ESP32 with socket for programming the ATtiny",
    "von oben gesehen. Am Sockel hängt kein BMP280 und keine andere Versorgung.":
        "seen from above. No BMP280 and no other supply is connected to the socket.",
    "IO16 → Pin 3 (Funktionstest)": "IO16 → pin 3 (function test)",
    "TCK (IO13) → Pin 8 (VCC)": "TCK (IO13) → pin 8 (VCC)",
    "GND → Pin 4 (GND)": "GND → pin 4 (GND)",
    "IO26 → Pin 1 (Reset)": "IO26 → pin 1 (reset)",
    "IO18 → Pin 7 (SCK)": "IO18 → pin 7 (SCK)",
    "IO19 → Pin 6 (MISO)": "IO19 → pin 6 (MISO)",
    "IO23 → Pin 5 (MOSI)": "IO23 → pin 5 (MOSI)",

    # esp32-eingang, esp32-p11
    "ESP32 am Bumper-Eingang des Roboters": "ESP32 at the bumper input of the robot",
    "ESP32 am Bumper-Stecker P11 (Ardumower PCB 1.4)": "ESP32 at the bumper connector P11 (Ardumower PCB 1.4)",
    "ESP32 von oben (Bauteilseite). Der BMP280 bleibt angeschlossen, hier ist er weggelassen.":
        "ESP32 from above (component side). The BMP280 stays connected, it is left out here.",
    "Nur zwei Leitungen": "Only two wires",
    "Strom bekommt der ESP32 beim Testen über USB.": "For testing, the ESP32 is powered over USB.",
    "Zum Roboter gehen nur Masse und Signal.": "Only ground and signal go to the robot.",
    "Ausgang: IO17 → Bumper-Eingang": "Output: IO17 → bumper input",
    "Masse: GND → GND des Roboters": "Ground: GND → GND of the robot",
    "Vorher messen: Bumper-Eingang gegen GND höchstens 3,3 V": "Measure first: bumper input to GND 3.3 V at most",
    "(Roboter an, nichts eingesteckt).": "(robot on, nothing plugged in).",
    "P11 liefert keinen Strom": "P11 supplies no power",
    "Von P11 geht das nicht: Dort liegen nur Masse und Signal.": "P11 cannot do that: it only has ground and signal.",
    "Ausgang: IO17 → P11 Pin 4 (links)": "Output: IO17 → P11 pin 4 (left)",
    "Masse: GND → P11 Pin 1 oder 2": "Ground: GND → P11 pin 1 or 2",
    "Für rechts statt links: grün an Pin 3.": "For right instead of left: green to pin 3.",
    "Vorher messen: Pin 4 gegen Pin 1 ca. 3,3 V": "Measure first: pin 4 to pin 1 about 3.3 V",
    "(Mäher an, nichts eingesteckt).": "(mower on, nothing plugged in).",
    "Lage von Pin 1 auf der Platine am Aufdruck prüfen,": "Check the position of pin 1 on the board itself,",
    "gezeichnet ist die Reihenfolge aus dem Schaltplan.": "the order shown is the one of the circuit diagram.",

    # gesamt
    "Gesamtbild: alle Leitungen am ESP32": "Overview: all wires at the ESP32",
    "Alles von oben gesehen (Bauteilseite). Gebraucht werden nur die beiden inneren Pinreihen.":
        "Everything seen from above (component side). Only the two inner pin rows are needed.",
    "Antenne oben, USB unten": "antenna up, USB down",
    "zum Bumper-Eingang am Roboter": "to the bumper input of the robot",
    "(erst später)": "(later)",
    "Stromversorgung 3,3 V": "3.3 V supply",
    "(später, statt USB)": "(later, instead of USB)",
    "2-polige Stiftleiste,": "2-pin header,",
    "vom Roboter bereitgestellt": "provided by the robot",
    "VCC = 5 V!": "VCC = 5 V!",
    "Stiftleiste → ESP32 (später)": "Pin header → ESP32 (later)",
    "3,3 V → 3.3V": "3.3 V → 3.3V",
    "ESP32 → ATtiny-Sockel": "ESP32 → ATtiny socket",
    "IO16 → Pin 3 (Test)": "IO16 → pin 3 (test)",
    "IO13, Aufdruck TCK → Pin 8 (VCC)": "IO13, marked TCK → pin 8 (VCC)",
    "ESP32 → Bumper-Eingang (später)": "ESP32 → bumper input (later)",
    "IO17 → Signal": "IO17 → signal",
    "Punkt: Leitungen verbunden": "Dot: wires are connected",
    "Lücke: nicht verbunden": "Gap: not connected",
    "USB und Stiftleiste nie gleichzeitig anschließen!": "Never connect USB and pin header together!",
    "Vor dem Einstecken immer erst das andere abziehen.": "Always unplug one before plugging in the other.",
    "An die Stiftleiste nur 3,3 V anlegen, keine 5 V.": "Only 3.3 V on the pin header, not 5 V.",
    "„VCC“ am ESP32 führt 5 V!": "“VCC” on the ESP32 carries 5 V!",
    "Nicht für den BMP280 benutzen, er verträgt nur 3,3 V.": "Not for the BMP280, it only tolerates 3.3 V.",
    "Sein Pin VCC kommt an den Pin 3.3V des ESP32 (innen links).": "Its pin VCC goes to pin 3.3V of the ESP32 (inner left).",

    # attiny-eingang
    "ATtiny mit BMP280 am Bumper-Eingang des Roboters": "ATtiny with BMP280 at the bumper input of the robot",
    "alles von oben (Bauteilseite), so kommt es später in den Roboter": "everything from above (component side), as it goes into the robot later",
    "3,3 V vom Roboter": "3.3 V from the robot",
    "SCL: Pin 7": "SCL: pin 7",
    "SDA: Pin 5": "SDA: pin 5",
    "Ausgang: Pin 3": "Output: pin 3",
    "Reset: Pin 1 über 10 kΩ an 3,3 V": "Reset: pin 1 via 10 kΩ to 3.3 V",
    "Punkt = Leitungen verbunden. Vorher messen: Bumper-Eingang gegen GND höchstens 3,3 V.":
        "Dot = wires are connected. Measure first: bumper input to GND 3.3 V at most.",

    # prinzip
    "So funktioniert der Luftschlauch-Bumper": "How the air-hose bumper works",
    "Frei: nichts berührt": "Clear: nothing touched",
    "Stoß: Schlauch eingedrückt": "Bump: hose squeezed",
    "Hindernis": "obstacle",
    "Druck ruhig": "steady pressure",
    "Druck steigt": "pressure rises",
    "frei": "clear",
    "ausgelöst": "triggered",
    "Ausgang offen": "output open",
    "Ausgang an Masse": "output to ground",
    "geschlossen": "closed",
    "weicher Schlauch, luftdicht": "soft hose, airtight",
    "dichter Platz für den BMP280": "sealed space for the BMP280",
    "(Drucksensor)": "(pressure sensor)",
    "Der Schlauch schließt eine feste Menge Luft ein.": "The hose encloses a fixed amount of air.",
    "Ein Stoß drückt den Schlauch zusammen, der Druck steigt überall im Schlauch – egal wo er getroffen wird.":
        "A bump squeezes the hose and the pressure rises everywhere in it, no matter where it is hit.",
    "Steigt der Druck schnell genug an, zieht der BaroBumper den Bumper-Eingang nach Masse, wie ein Schalter.":
        "If the pressure rises fast enough, BaroBumper pulls the bumper input to ground, like a switch.",
    "Schema, nicht maßstäblich": "schematic, not to scale",

    # uebersicht
    "Vom Basteltisch in den Roboter": "From the workbench into the robot",
    "auf dem Tisch": "on the bench",
    "am Roboter": "on the robot",
    "1. Ausprobieren und lernen": "1. Try out and learn",
    "ESP32 + BMP280 + Schlauch": "ESP32 + BMP280 + hose",
    "Handy zeigt den Druck,": "phone shows the pressure,",
    "mehrmals drücken = Schwelle": "a few presses = threshold",
    "2. ATtiny bespielen": "2. Program the ATtiny",
    "Chip in den Sockel am ESP32,": "chip into the socket,",
    "ein Knopf schreibt Firmware": "one button writes firmware",
    "und gelernte Werte": "and learned values",
    "3. Einbauen": "3. Install",
    "ATtiny + BMP280 im Roboter,": "ATtiny + BMP280 in the robot,",
    "Ausgang am Bumper-Eingang.": "output at the bumper input.",
    "Der ESP32 wird frei.": "The ESP32 is free again.",
    "Prototyp: Der Tischversuch mit ESP32 und BMP280 läuft.": "Prototype: the bench setup with ESP32 and BMP280 works.",
    "Noch nicht getestet: fertiger Schlauch, am Roboter, ATtiny ohne ESP32.":
        "Not tested yet: finished hose, on the robot, ATtiny without the ESP32.",
}
