# Troubleshooting

*Deutsch: [Fehlersuche](Fehlersuche.md)*

It is best to go in order: Does the ESP32 have power? Does the Wi-Fi work? Is the sensor there? Is the hose airtight? Does the signal reach the robot?

The serial monitor on the PC tells you a lot (`pio device monitor`, 115200 baud). All messages start with `#`. If the readings rush by too fast, the **s** key turns them off and on again.

## Flashing

**No port is found.**
- Try another USB cable, many are for charging only.
- Windows: The USB chip of the board is called **CH9102**. If there is no COM port in the device manager, install the driver of the manufacturer WCH.

**“Permission denied” (Linux).**
Your user is not in the group `dialout`, see [Getting started](Getting-started.md#step-1-prepare-the-programs-on-the-pc).

**“Port is busy” or “Access denied”.**
The serial monitor is still open. Close it and try again.

**It stops at “Connecting …”.**
While it is connecting, briefly connect **IO0 to GND** and press **RST**, then release IO0. The board has no button of its own for that.

**The build stops at the ATtiny.**
Building for the ESP32 also builds the ATtiny firmware. PlatformIO downloads more packages for that the first time, so check the internet connection and start again.

## Wi-Fi and web interface

**The Wi-Fi “BaroBumper” does not appear.**
- If a home Wi-Fi is stored and in reach, the hotspot does not open. Then open `http://barobumper.local/` in your home Wi-Fi.
- Otherwise it can take up to 20 seconds after switching on.

**The ESP32 does not get into the home Wi-Fi.**
- Enter the password again and check it with *Show password*.
- The ESP32 only supports **2.4 GHz**. It does not see networks that only use 5 GHz.
- Move closer to the router. Worse than about −80 dBm is too weak.

**`barobumper.local` does not work.**
Use the IP address (router or serial monitor). The phone must be in the same Wi-Fi, not in the guest network.

**The browser shows “file system missing”.**
The web interface was not flashed: `pio run -t uploadfs`.

**The page looks wrong or shows nothing.**
After an update, flash both parts (`upload` **and** `uploadfs`), then reload the page.

**“disconnected” is shown at the top right.**
The page reconnects every second. If it stays like that: check power and Wi-Fi. On the ESP32, measuring and triggering continue without Wi-Fi.

## Sensor

**“Sensor fault”, or `BMP280 not found` in the monitor.**
1. Unplug USB and compare every wire with the [picture](Wiring.md#1-esp32-with-bmp280). The most common mistake: the pin names are on the back, from the front the order is reversed.
2. SDA and SCL swapped? SDA to IO21, SCL to IO22.
3. Check the solder joints. Cold joints are dull and crumbly.
4. Plug in USB and measure at the sensor: about 3.3 V between VCC and GND.
5. If the sensor is still not found: on the module connect **CSB to VCC** and **SDO to GND**. Normally both stay unconnected.

**The monitor shows `# dropout` with `the sensor has restarted`, or `# first attempt: I2C error`.**
The sensor briefly loses its supply. Usually **GND at the sensor** has no proper contact: it then only runs via the data lines and fails as soon as these are idle for a moment.
1. Unplug USB. Measure the resistance between the GND pin **right at the sensor module** and GND at the ESP32: below 1 Ω. Wiggle the cable while measuring.
2. The same for VCC and 3.3V.
3. Resolder the bad joint or replace the cable.

The dropouts are bridged, but single readings may be wrong. So always fix the cause.

**The fault only occurs sometimes.**
Loose contact or wires that are too long. Shorten, resolder, move them and watch the display.

## Hose and readings

**The pressure hardly rises when pressing.**
- Leak: press the hose and hold it. If the curve sinks meanwhile, air is escaping. Check the glue around the wires first, then the printed walls, with a little soapy water. **Disconnect the sensor from power first and keep it dry.**
- Air space too large or hose too hard.
- The hose is kinked, nothing gets past the kink.

**Triggers without being touched.**
- Threshold too low: [learn](Operation.md#learning) again or raise it under [Custom](Operation.md#learned-and-custom). Check which set is active.
- In the sun: set a shorter tracking time.
- The hose gets squeezed or hits something while driving.

**Changed values have no effect.**
- Does it say “Not saved” below the table? Then tap *Apply*.
- Is *Custom* active? Values entered by hand only apply to that column.
- Is a [test](Operation.md#testing) running? Then the test threshold applies for the time being.

**Stays “triggered” although nothing is pressing.**
While triggered, the zero point stands still, so that a pressed hose does not count as clear. If fast warming triggered it, it therefore stays that way. Tap *Set zero point again* or restart; the hose must not be pressed. With the ATtiny, switching off and on helps.

**Was the hose pressed when switching on?**
Then the zero point is wrong. Let go and restart.

**Slow pushing is not detected.**
Set a longer tracking time, see [Settings](Operation.md#tracking-time-of-the-zero-point-default-10-s-allowed-5-to-3600-s).

## Learning and ATtiny
The messages are explained there: [Learning](Operation.md#learning), [Programming the ATtiny](ATtiny-en.md#if-it-does-not-work).

**The programmed ATtiny keeps reporting “triggered” in the robot.**
1. Does it get 3.3 V? Measure between pin 8 and pin 4.
2. Is the BMP280 connected correctly? SDA to pin 5, SCL to pin 7. If that does not help, connect CSB to VCC and SDO to GND.
3. Check the pull-ups: without power, measure between VCC and SDA and between VCC and SCL. The module has its own, about 10 kΩ each is expected.
4. Program it again.

## On the robot

**The robot does not react.**
1. Does the web interface show “triggered” when you press? If not, it is the hose or the threshold.
2. Is the **ground** connected (GND to GND of the robot)?
3. Measure the voltage from the signal pin to ground: clear about 3.3 V, triggered close to 0 V.
4. Is the bumper enabled in the controller?
5. Some controllers deliberately ignore the bumper for a short time after starting to drive.

**The robot always sees the bumper as pressed.**
Unplug the connector at the bumper input (switch off first). If that solves it, the cause is the BaroBumper: sensor fault, see above. If it stays, the cause is the controller or its configuration.
