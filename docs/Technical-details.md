# Technical details

*Deutsch: [Technik](Technik.md)*

Brief notes for anyone who wants to know more or change something. You do not need this page to build one.

## Triggering
- **Triggers** at pressure ≥ zero point + threshold. **Clear** below half the threshold and after the hold time, counted from the moment it triggered.
- **Zero point:** mean of the first 32 readings (about 0.2 s), then a moving average with the tracking time. Frozen while triggered.
- **Sensor fault:** 100 ms without a valid reading, counts as triggered. Invalid are transfer errors, values outside 30,000 to 200,000 Pa and the raw value 0x80000 (the sensor has not measured). Afterwards it continues with the old zero point. Tested on the ESP32: sensor unplugged while running, output LOW, clear again after plugging it back in.
- **Short dropouts** below 100 ms change neither state nor zero point. The sensor is set up again immediately after a read error, and after 30 ms without new readings.
- **Output:** LOW when triggered, high impedance when clear (open drain, like a switch to ground). Until the firmware runs, and without power, it is undefined.
- **Learning:** A press counts from three times the noise, at least 10 Pa. Threshold: initially 50 % of the mean of the selected presses, adjustable from 20 to 200 %. The range is limited further: at least three times the noise and 20 Pa, at most 5000 Pa. A value set by hand is kept in Pa when the selection changes and is only limited to the new range. Before a press is recorded again, only the zero point is measured again for 1 s, the noise stays the one from the beginning.
- **Test:** The temporary threshold is only kept in RAM, together with hold time and tracking time of “Learned”. The ESP32 asks every second whether a page is still connected (WebSocket ping, answered by the browser itself). 60 s without an answer end the test. Any open page will do, also on another device.

Threshold, hold time, tracking time and the limits for learning (40 Pa, three times, 10 Pa) are **estimates** until there are measurements from a real hose.

## Sensor
[BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf) (data sheet) over I²C at 400 kHz (ESP32), address 0x76 or 0x77 (detected), oversampling ×1, filter off, standby 0.5 ms. Measured on the ESP32: about 166 readings per second. ATtiny in the simulator: 145 to 167.

## ESP32
- Measuring, triggering and the output run alone on core 1. Wi-Fi and web server run on core 0. Only when Wi-Fi is switched on can measuring stall for a few milliseconds.
- Live data: WebSocket `/ws`, one binary packet every 50 ms (layout in `src/web.cpp` at `mainLoop`). Learning, ATtiny and settings are sent as JSON.
- Wi-Fi: 15 s attempt, then hotspot (192.168.4.1). If a home Wi-Fi is stored, the hotspot retries it every minute as long as no device is connected.
- Credentials and settings are stored unencrypted in NVS (namespaces `wlan` and `bumper`).
- Keys in `bumper`: `thr`, `hold`, `track` = Custom (the same as in older versions, so nothing is lost in an update), `l_thr`, `l_hold`, `l_track` = Learned, `active` = 0 Custom, 1 Learned. The old flag `learned` is no longer read.

| Interface (POST) | Effect |
|---|---|
| `/api/settings` (`thr`, `hold`, `track`) | Save custom values |
| `/api/copy`, `/api/defaults` | Learned values or defaults to Custom |
| `/api/active` (`set` = `own` or `learned`) | Select the active set (`own` = Custom) |
| `/api/zero` | Set the zero point again |
| `/api/learn/start` (`count` = 1 to 8), `/cancel` | Start learning, cancel or discard |
| `/api/learn/select`, `/deselect`, `/remove`, `/again` (`press` = 1 to 8) | Select or deselect a press, delete it, record it again |
| `/api/learn/threshold` (`thr` = 20 to 5000) | Temporary threshold in Pa, limited to the allowed range |
| `/api/test/start`, `/stop` | Test with the temporary threshold |
| `/api/test/reset` | Reset counter and last press in the test |
| `/api/learn/apply` (`thr` = threshold shown) | Save to Learned, only if `thr` is still correct |
| `/api/attiny/check`, `/program` (`set`) | Check chip, program |
| `/api/wifi` (`ssid`, `pass`), `/api/forget` | Save Wi-Fi, forget it (with restart) |

The ESP32 checks all input itself and answers with a message, in German or English depending on `Accept-Language`: 400 = value not allowed or missing, 409 = not possible right now (e.g. nothing learned yet), 500 = saving failed, 503 = too many requests at once.

With GET, `/api/scan` returns the Wi-Fi networks found, with POST it scans again.

**Serial output** (115200 baud): `<ms>⇥<Pa>` per reading (the `s` key toggles it), `# rate <n>/s` every second, `# …` for messages. The serial output is always in English.

**Message `# dropout`** (at most one per second, the number counts all of them): reason, I²C error code (-1 = no answer, 263 = bus stuck) and the registers of the sensor right afterwards. `ctrl_meas` 0x27 = still our settings, so the bus was disturbed. 0x00 = default, the sensor has restarted. `config` is 0x00 in both cases.

## ATtiny
8 MHz internal clock, 3.3 V, watchdog 250 ms. The flash is 41 % full on the ATtiny85 and 81 % on the ATtiny45.

**Fuses** (basic settings of the chip): low `0xE2`, high `0xD5`, extended `0xFF`. Only these differ from the factory state: full clock instead of 1/8, brown-out detection (2.7 V), and the EEPROM is kept when erasing.

> **Never change RSTDISBL, DWEN and SPIEN.** Otherwise the chip can only be rescued with a high-voltage programmer. The build stops if the values would allow that.

**EEPROM**, written by the ESP32, numbers with the low byte first:

| Byte | Content |
|---|---|
| 0 | format version (1) |
| 1–2 | threshold in Pa |
| 3–4 | hold time in ms |
| 5–6 | tracking time in s |
| 7 | CRC-8 of bytes 0–6 (polynomial 0x07, initial value 0xFF) |

**Programming:** read the signature, erase, write and verify firmware and EEPROM, finally the fuses and the function test. Nothing is written if the signature is unknown, lock bits never are. The function test shows that the firmware runs and pin 3 switches: without a sensor it must go LOW.

## Inputs with 5 V
The output is meant for inputs with **3.3 V** and must not be connected directly to 5 V. If the bumper input works with 5 V, a Schottky diode BAT85 belongs in the signal wire, ring (cathode) towards the BaroBumper. This has not been tested.

The [example Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md#technical-data-of-the-input) shows what such an input looks like in detail.

## Building and testing
```
pio run                            # ESP32, also builds both ATtiny firmwares
pio run -e attiny85 -e attiny45    # ATtiny only
pio test -e native                 # tests on the PC
python3 scripts/bilder.py          # draw the SVG pictures in docs/bilder again, German and English
```

| Folder | Content |
|---|---|
| `lib/bumper`, `lib/learn` | triggering and learning, the same on ESP32, ATtiny (triggering only) and PC |
| `lib/trial` | test of the threshold: counting, peak, end without connection |
| `lib/profiles` | learned and custom values, active set, input checks |
| `lib/bmp280_calc`, `lib/isp`, `lib/attiny_image` | conversion, programming, EEPROM and fuses |
| `src`, `src/attiny` | firmware for ESP32 and ATtiny |
| `data` | web interface. Its texts are in German there, the English ones are in `i18n.js` |

Limits and defaults are only defined in `lib/bumper/bumper.h` and `lib/learn/learn.h`.
