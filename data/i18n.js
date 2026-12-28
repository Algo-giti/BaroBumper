// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
// Texts of both pages. German is written in the pages and scripts themselves,
// EN has the English text for each of them. {0}, {1} ... are values.
// After a "|" is a note that is never shown: same German word, other meaning.
'use strict';

const EN = {
  // index.html
  'getrennt': 'disconnected',
  'verbunden': 'connected',
  'Netz: –': 'Network: –',
  'WLAN einrichten': 'Set up Wi-Fi',
  'WLAN vergessen': 'Forget Wi-Fi',
  'Lernen': 'Learn',
  'Es läuft ein': 'A',
  'Test': 'test',
  'mit der vorläufigen Schwelle': 'is running with the temporary threshold',
  'Pa. Die Werte unten gelten erst danach wieder.': 'Pa. The values below apply again once it has ended.',
  'Druck': 'Pressure',
  'Messrate': 'Sample rate',
  'Spanne 10 s': 'Range 10 s',
  'Anhalten': 'Pause',
  'Weiter': 'Resume',
  'Einstellungen': 'Settings',
  'Gelernt': 'Learned',
  'Eigene': 'Custom',
  'Schwelle': 'Threshold',
  'Haltezeit': 'Hold time',
  'Nachführzeit': 'Tracking time',
  'Erklärung zu Schwelle': 'About the threshold',
  'Erklärung zu Haltezeit': 'About the hold time',
  'Erklärung zu Nachführzeit': 'About the tracking time',
  'Schwelle kleiner': 'Lower threshold',
  'Schwelle größer': 'Higher threshold',
  'Haltezeit kleiner': 'Shorter hold time',
  'Haltezeit größer': 'Longer hold time',
  'Nachführzeit kleiner': 'Shorter tracking time',
  'Nachführzeit größer': 'Longer tracking time',
  'So weit muss der Druck über den Nullpunkt steigen. Klein: Schon leichtes Berühren löst aus, manchmal auch Holpern. Groß: Erst ein kräftiger Stoß löst aus.':
    'How far the pressure must rise above the zero point. Low: a light touch triggers, sometimes bumpy ground too. High: only a strong push triggers.',
  'So lange bleibt mindestens „ausgelöst“. Klein: Nach dem Loslassen sofort wieder frei, aber der Roboter kann kurze Stöße übersehen. Groß: Auch kurze Stöße kommen sicher an, dafür wird es später wieder frei.':
    'How long it stays “triggered” at least. Short: clear again right after release, but the robot may miss short bumps. Long: short bumps are noticed too, but it takes longer to clear.',
  'So träge folgt der Nullpunkt langsamen Druckänderungen. Klein: Sonne und Wetter stören nicht, aber langsames Andrücken wird nicht erkannt. Groß: Auch langsames Andrücken löst aus, schnelle Erwärmung aber ebenso.':
    'How slowly the zero point follows slow pressure changes. Short: sun and weather do not matter, but slow pushing is not detected. Long: slow pushing triggers too, but so does fast warming.',
  'Nicht gespeichert': 'Not saved',
  'Übernehmen': 'Apply',
  'Verwerfen': 'Discard',
  'Selten gebraucht': 'Rarely needed',
  'Gelernte Werte in Eigene kopieren': 'Copy learned values to custom',
  'Eigene auf Standardwerte': 'Reset custom to defaults',
  'Nullpunkt neu setzen': 'Set zero point again',
  'Serielle Ausgabe je Messung': 'Serial output for every sample',
  'Beim Setzen des Nullpunkts darf der Schlauch nicht gedrückt sein; der Ausgang meldet dabei kurz „ausgelöst“. Die Standardwerte sind vorläufig, bis Messwerte vom echten Schlauch da sind.':
    'Do not press the hose while setting the zero point; the output briefly reports “triggered”. The defaults are provisional until there are measurements from a real hose.',
  'So leicht drücken, wie der Bumper gerade noch auslösen soll. Jedes Mal an einer anderen Stelle.':
    'Press as lightly as the bumper should still trigger. Use a different spot each time.',
  'Anzahl der Drücke': 'Number of presses',
  'Gespeichert wird erst am Ende. Bis dahin arbeitet der Bumper mit den aktiven Werten weiter.':
    'Nothing is saved until the end. Until then the bumper keeps working with the active values.',
  'Druckkurve der letzten 20 Sekunden': 'Pressure curve of the last 20 seconds',
  'Nochmal': 'Try again',
  'Abbrechen': 'Cancel',
  'Letzter Druck': 'Last press',
  'Ausgelöst': 'Triggered',
  'mal': 'times',
  'Zurücksetzen': 'Reset',
  'Nur Drücke mit Haken zählen.': 'Only ticked presses count.',
  'leichtes Berühren': 'light touch',
  'kräftiger Stoß': 'strong push',
  'Testen': 'Test',
  'Ohne Test übernehmen': 'Apply without test',
  'Neu beginnen': 'Start over',
  'Zurück': 'Back',
  'Druckkurve': 'Pressure curve',
  'Pa ist unter „Gelernt“ gespeichert, aber nicht aktiv.': 'Pa is saved under “Learned”, but not active.',
  'Ausgelöst wird noch nach „Eigene“.': '“Custom” still decides when it triggers.',
  'Gelernt aktivieren': 'Activate learned',
  'Bei „Eigene“ bleiben': 'Keep “Custom”',
  'Fortschritt': 'Progress',
  'Das wird in den Chip geschrieben': 'What is written to the chip',
  'Werte': 'Values',
  'Firmware-Stand': 'Firmware version',
  'Größe': 'Size',
  'Vorgewählt ist der Satz, der auf dem ESP32 aktiv ist. Ändern: Reiter':
    'The set that is active on the ESP32 is preselected. To change the values: tab',
  '. „Chip prüfen“ liest nur die Kennung und schreibt nichts.': '. “Check chip” only reads the signature and writes nothing.',
  'Es wurde noch nicht gelernt. Die Schwelle ist nur ein Standardwert oder von Hand eingestellt und passt vielleicht nicht zum Schlauch. Am besten zuerst im Reiter':
    'Nothing has been learned yet. The threshold is only a default or was set by hand and may not suit the hose. It is best to open the tab',
  'ein paarmal drücken.': 'first and press a few times.',
  'Chip prüfen': 'Check chip',
  'Bespielen': 'Program',
  'So herum in den Sockel': 'This way round in the socket',
  'Sockel von oben: Der Punkt auf dem Chip (Pin 1) liegt oben links bei der Leitung zu GPIO26.':
    'Socket from above: the dot on the chip (pin 1) is at the top left, next to the wire to GPIO26.',
  'Der Sockel hat nur während eines Vorgangs Strom. Sonst darf der Chip jederzeit gewechselt werden.':
    'The socket only has power during a job. At any other time the chip may be swapped.',

  // app.js: live and settings
  'frei': 'clear',
  'ausgelöst': 'triggered',
  'Sensorfehler': 'Sensor fault',
  'Ausgang hochohmig': 'Output open (high impedance)',
  'Ausgang zieht nach Masse': 'Output pulls to ground',
  'Keine gültigen Messwerte, Ausgang zieht nach Masse': 'No valid readings, output pulls to ground',
  'Nullpunkt wird gesetzt …': 'Setting the zero point …',
  'Keine Verbindung, Zustand unbekannt': 'No connection, state unknown',
  '● aktiv': '● active',
  'aktivieren': 'activate',
  'noch nichts gelernt': 'nothing learned yet',
  'Erlaubt {0} bis {1} {2}, Standard {3} {2}.': 'Allowed: {0} to {1} {2}, default {3} {2}.',
  'Keine Verbindung zum BaroBumper.': 'No connection to the BaroBumper.',
  'Gespeichert: {0}. Gilt ab sofort.': 'Saved: {0}. In effect now.',
  'Gespeichert: {0}. Gilt nach dem Test.': 'Saved: {0}. In effect after the test.',
  'Gespeichert, aber nicht aktiv: {0}.': 'Saved, but not active: {0}.',
  'Eigene aktivieren': 'Activate custom',
  '„{0}“ ist jetzt aktiv.': '“{0}” is now active.',
  'Es gelten die zuletzt gespeicherten Werte, nicht die geänderten.': 'The values saved last apply, not the edited ones.',
  'Nicht gespeichert. Bitte eine ganze Zahl von {0} bis {1} {2} eingeben.': 'Not saved. Please enter a whole number from {0} to {1} {2}.',
  'Änderungen verworfen.': 'Changes discarded.',
  'Eigene Werte ({0}) mit den gelernten ({1}) überschreiben?': 'Overwrite the custom values ({0}) with the learned ones ({1})?',
  'Alle drei eigenen Werte auf Standard zurücksetzen und speichern?': 'Reset all three custom values to their defaults and save them?',
  'Nullpunkt wird neu gesetzt.': 'The zero point is being set again.',
  'Die geänderten Werte sind nicht gespeichert und gehen beim Umschalten der Sprache verloren. Trotzdem umschalten?':
    'The edited values are not saved and will be lost when the language is switched. Switch anyway?',

  // app.js: learning and test
  'Keine Verbindung': 'No connection',
  'Wie oft drücken?': 'How many presses?',
  'Aufnehmen': 'Record',
  'Auswählen und Schwelle einstellen': 'Select and set the threshold',
  'Gespeichert': 'Saved',
  'Schritt {0} von 4': 'Step {0} of 4',
  'Druck {0} wiederholen': 'Repeat press {0}',
  'Druck {0} löschen': 'Delete press {0}',
  'Druck {0} von {1}:': 'Press {0} of {1}:',
  'Druck {0}': 'Press {0}',
  'Druck {0}: jetzt': 'Press {0}: now',
  'Druck {0}: fertig': 'Press {0}: done',
  'Der Ruhedruck wird gemessen': 'Measuring the pressure at rest',
  'Nicht berühren': 'Do not touch',
  'noch {0} s': '{0} s left',
  'jetzt drücken': 'press now',
  'noch {0} s Zeit': '{0} s left',
  'loslassen': 'let go',
  'Spitze {0} Pa': 'Peak {0} Pa',
  'Abgebrochen': 'Stopped',
  'Zu unruhig': 'Too unsteady',
  'Der Druck schwankte um {0} Pa, erlaubt sind {1} Pa. Erst drücken, wenn es angezeigt wird.':
    'The pressure varied by {0} Pa, {1} Pa are allowed. Only press when told to.',
  'Keine gültigen Messwerte. Verkabelung prüfen.': 'No valid readings. Check the wiring.',
  'Zeit abgelaufen': 'Time is up',
  '{0} s lang kein vollständiger Druck. Etwas kräftiger drücken und ganz loslassen.':
    'No complete press for {0} s. Press a little harder and let go completely.',
  'Nicht wiederholt: Der Druck war zu unruhig. Erst bei „jetzt drücken“ drücken.':
    'Not repeated: the pressure was too unsteady. Only press at “press now”.',
  'Nicht wiederholt: Der Sensor lieferte keine gültigen Werte.': 'Not repeated: the sensor gave no valid readings.',
  'Nicht wiederholt: Es wurde kein vollständiger Druck erkannt.': 'Not repeated: no complete press was detected.',
  'Nur ein Test, nicht gespeichert': 'Only a test, not saved',
  'Lernen geht auf dem Gerät weiter. Ein Test endet nach 60 s ohne Verbindung.':
    'Learning continues on the device. A test ends after 60 s without a connection.',
  'Wiederholen': 'Repeat',
  'Löschen': 'Delete',
  'gelöscht': 'deleted',
  'löst aus': 'triggers',
  'löst nicht aus': 'no trigger',
  'Kein Druck ausgewählt. Mindestens einer muss einen Haken haben.': 'No press selected. At least one must be ticked.',
  '{0} und {1}': '{0} and {1}',
  'Keiner der gewählten Drücke würde auslösen. Schwelle kleiner stellen.': 'None of the selected presses would trigger. Lower the threshold.',
  'Druck {0} würde nicht auslösen. Schwelle kleiner stellen.': 'Press {0} would not trigger. Lower the threshold.',
  'Druck {0} würden nicht auslösen. Schwelle kleiner stellen.': 'Presses {0} would not trigger. Lower the threshold.',
  'Druck {0} würde nicht auslösen. Schwelle kleiner stellen oder Haken entfernen.': 'Press {0} would not trigger. Lower the threshold or untick it.',
  'Druck {0} würden nicht auslösen. Schwelle kleiner stellen oder Haken entfernen.': 'Presses {0} would not trigger. Lower the threshold or untick them.',
  '{0} % vom Mittelwert': '{0} % of the mean',
  'Mittelwert: {0} Pa': 'Mean: {0} Pa',
  'Das ist der höchste erlaubte Wert.': 'This is the highest value allowed.',
  'Das ist der kleinste erlaubte Wert.': 'This is the lowest value allowed.',
  'Weniger geht nicht, sonst löst das Rauschen aus (±{0} Pa).': 'It cannot go lower, or noise would trigger it (±{0} Pa).',
  'Der Test wurde beendet, weil 60 s lang keine Seite verbunden war. Es gelten wieder die vorherigen Werte.':
    'The test was ended because no page was connected for 60 s. The previous values apply again.',
  'Alle Drücke verwerfen und neu beginnen?': 'Discard all presses and start over?',
  'Test beendet. Es gilt wieder „{0}“ mit {1} Pa.': 'Test ended. “{0}” applies again with {1} Pa.',
  'Schwelle {0} Pa ist unter „Gelernt“ gespeichert und aktiv.': 'Threshold {0} Pa is saved under “Learned” and active.',
  '„Eigene“ bleibt aktiv.': '“Custom” stays active.',

  // app.js: ATtiny
  'Chip erkennen': 'Identify chip',
  'Löschen|Chip': 'Erase',
  'Firmware schreiben': 'Write firmware',
  'Firmware prüfen': 'Verify firmware',
  'Werte schreiben': 'Write values',
  'Werte prüfen': 'Verify values',
  'Fuses schreiben und prüfen': 'Write and verify fuses',
  'Funktionstest': 'Function test',
  'Chip falsch herum?': 'Chip the wrong way round?',
  'Die Versorgung am Sockel bricht ein. Der Chip steckt falsch herum (Punkt = Pin 1, siehe Bild) oder es gibt einen Kurzschluss.':
    'The supply at the socket collapses. The chip is the wrong way round (dot = pin 1, see picture) or there is a short circuit.',
  'Kein Chip gefunden': 'No chip found',
  'Der Chip antwortet nicht. Er fehlt, steckt falsch herum (Punkt = Pin 1, siehe Bild) oder hat keinen Kontakt.':
    'The chip does not answer. It is missing, the wrong way round (dot = pin 1, see picture) or has no contact.',
  'Falscher Chip': 'Wrong chip',
  'Kennung {0}. Es gehen nur ATtiny85 (1E 93 0B) und ATtiny45 (1E 92 06). Es wurde nichts geschrieben.':
    'Signature {0}. Only ATtiny85 (1E 93 0B) and ATtiny45 (1E 92 06) work. Nothing was written.',
  'Prüfen fehlgeschlagen': 'Verification failed',
  'Im Schritt „{0}“ kam etwas anderes zurück als geschrieben. Sitz des Chips und Leitungen prüfen, dann erneut bespielen. Den Chip so nicht einbauen.':
    'In the step “{0}” the data read back differs from what was written. Check the fit of the chip and the wires, then program it again. Do not install the chip like this.',
  'Funktionstest nicht bestanden': 'Function test failed',
  'Pin 3 (PB4) liegt schon vor dem Start auf Masse. Leitung zu GPIO16 auf Kurzschluss prüfen, dann erneut bespielen.':
    'Pin 3 (PB4) is at ground even before the start. Check the wire to GPIO16 for a short circuit, then program it again.',
  'Der Chip meldet nicht dauerhaft „ausgelöst“. Leitung von Pin 3 (PB4) zu GPIO16 prüfen, dann erneut bespielen.':
    'The chip does not keep reporting “triggered”. Check the wire from pin 3 (PB4) to GPIO16, then program it again.',
  'Keine Verbindung. Ein laufender Vorgang geht auf dem Gerät weiter.': 'No connection. A running job continues on the device.',
  'Chip nicht herausnehmen': 'Do not remove the chip',
  '{0} erkannt': '{0} found',
  'Kennung {0}. Es wurde nichts geschrieben.': 'Signature {0}. Nothing was written.',
  '{0} ist fertig': '{0} is ready',
  'Bespielt und geprüft mit „{0}“: {1}. Funktionstest bestanden: Ohne Sensor meldet der Chip „ausgelöst“. Er kann jetzt heraus.':
    'Programmed and verified with “{0}”: {1}. Function test passed: without a sensor the chip reports “triggered”. It can be taken out now.',
  'ATtiny bespielen': 'Program an ATtiny',
  'Chip wie im Bild einsetzen, dann „Bespielen“.': 'Insert the chip as shown, then “Program”.',
  'unbekannt': 'unknown',
  '{0} Byte (ATtiny85), {1} Byte (ATtiny45)': '{0} bytes (ATtiny85), {1} bytes (ATtiny45)',
  'Es wurde noch nicht gelernt. Trotzdem mit der Schwelle {0} Pa bespielen?': 'Nothing has been learned yet. Program with the threshold {0} Pa anyway?',

  // app.js: network and curves
  'Hotspot „{0}“ (offen), IP {1}': 'Hotspot “{0}” (open), IP {1}',
  'gespeichertes WLAN „{0}“ nicht erreichbar': 'saved Wi-Fi “{0}” not reachable',
  'WLAN „{0}“': 'Wi-Fi “{0}”',
  'Für die Anzeige verworfen: {0}': 'Dropped from the display: {0}',
  'WLAN „{0}“ vergessen? BaroBumper startet neu und öffnet den Hotspot „BaroBumper“.':
    'Forget the Wi-Fi “{0}”? BaroBumper restarts and opens the hotspot “BaroBumper”.',
  'WLAN gelöscht, Neustart … Danach mit dem WLAN „BaroBumper“ verbinden.': 'Wi-Fi deleted, restarting … Then connect to the Wi-Fi “BaroBumper”.',
  'Fehler: {0}': 'Error: {0}',
  'Warte auf Daten …': 'Waiting for data …',
  'Keine Kurve aufgezeichnet': 'No curve recorded',
  'Nullpunkt': 'Zero point',
  'Nullpunkt {0} Pa': 'Zero point {0} Pa',
  'Schwelle +{0} Pa': 'Threshold +{0} Pa',
  'Neue Schwelle +{0} Pa': 'New threshold +{0} Pa',

  // setup.html
  'BaroBumper – WLAN einrichten': 'BaroBumper – Wi-Fi setup',
  'Gefundene WLANs': 'Wi-Fi networks found',
  'Neu suchen': 'Search again',
  'WLAN-Name': 'Wi-Fi name',
  'Passwort (leer bei offenem WLAN)': 'Password (empty for an open Wi-Fi)',
  'Passwort anzeigen': 'Show password',
  'Speichern und neu starten': 'Save and restart',
  'Zur Weboberfläche (Live)': 'To the web interface (Live)',
  '– sie läuft auch im Hotspot.': '– it works in the hotspot too.',
  'Keine WLANs gefunden. Name unten von Hand eingeben.': 'No Wi-Fi networks found. Enter the name below by hand.',
  '{0} (offen)': '{0} (open)',
  'suche …': 'searching …',
  'Fehler, neuer Versuch …': 'Error, trying again …',
  'Speichere …': 'Saving …',
  'Gespeichert. BaroBumper startet neu und verbindet sich mit „{0}“. Das Handy wieder ins Heim-WLAN wechseln und http://barobumper.local/ öffnen. Klappt die Verbindung nicht, erscheint nach ca. 15 s wieder der Hotspot „BaroBumper“.':
    'Saved. BaroBumper restarts and connects to “{0}”. Switch the phone back to your home Wi-Fi and open http://barobumper.local/. If the connection fails, the hotspot “BaroBumper” appears again after about 15 s.',
};

// Language: chosen before, otherwise the one of the browser. Everything but German gets English.
let storedLang = null;
try { storedLang = localStorage.getItem('lang'); } catch (e) { /* storage blocked */ }
const LANG = ['de', 'en'].includes(storedLang) ? storedLang : /^de\b/i.test(navigator.language) ? 'de' : 'en';

function t(text, ...values) {
  const s = LANG === 'en' && EN[text] || text.replace(/\|.*$/, '');
  return s.replace(/\{(\d)\}/g, (_, i) => values[i]);
}

// Requests to the device: its answers come in the language of the page.
const api = (url, options = {}) => fetch(url, { ...options, headers: { 'Accept-Language': LANG } });

// Texts written in the page. Runs once, before the other scripts change anything.
document.documentElement.lang = LANG;
if (LANG === 'en') {
  document.title = t(document.title);
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  while (walker.nextNode()) {
    const [, before, text, after] = walker.currentNode.data.match(/^(\s*)([^]*?)(\s*)$/);
    const key = text.replace(/\s+/g, ' ');
    if (EN[key]) walker.currentNode.data = before + EN[key] + after;
  }
  for (const name of ['aria-label', 'alt']) {
    for (const e of document.querySelectorAll(`[${name}]`)) e.setAttribute(name, t(e.getAttribute(name)));
  }
  for (const img of document.querySelectorAll('img[data-src-en]')) img.src = img.dataset.srcEn;
}

// Button with the name of the other language. A page may ask before it is left (return false).
let mayLeave = () => true;
const langButton = document.getElementById('lang');
langButton.textContent = LANG === 'en' ? 'Deutsch' : 'English';
langButton.lang = LANG === 'en' ? 'de' : 'en';
langButton.addEventListener('click', () => {
  if (!mayLeave()) return;
  try { localStorage.setItem('lang', langButton.lang); } catch (e) { return; }
  location.reload();
});
