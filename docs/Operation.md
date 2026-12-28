# Operation

*Deutsch: [Bedienung](Bedienung.md)*

The web interface runs on the ESP32. You need no app and no internet, just a browser: **`http://barobumper.local/`** or the IP address. Light or dark follows the phone.

**Language:** German if the browser is set to German, otherwise English. The button at the top right switches. The browser remembers your choice, separately for `barobumper.local` and the IP address.

*All pictures with simulated data. The defaults are estimates, measurements on a real hose are still to come.*

| Tab | What for |
|---|---|
| [Live](#live) | pressure curve, state and [settings](#settings) |
| [Learn](#learning) | find the threshold by pressing and [test](#testing) it |
| ATtiny | program the chip for the robot, see [Programming the ATtiny](ATtiny-en.md) |

## Live

| Clear | Triggered | Sensor fault |
|---|---|---|
| <img src="bilder/web-live-frei-en.png" alt="State clear, green" width="250"> | <img src="bilder/web-live-ausgeloest-en.png" alt="State triggered, red" width="250"> | <img src="bilder/web-live-sensorfehler-en.png" alt="State sensor fault, brown" width="250"> |

- **clear** (green): Nothing is pressing. The robot sees an open switch.
- **triggered** (red): The hose is pressed. The robot sees a pressed switch.
- **Sensor fault** (brown): There have been no valid readings for at least 0.1 s. To be safe, “triggered” is reported as well.

**The curve** shows the last 10 seconds:
- **blue:** measured pressure
- **green dashed:** zero point, i.e. the pressure at rest
- **red dashed:** threshold. It triggers when blue rises above red.

**Above and below:**
- *Range 10 s*: difference between the highest and the lowest pressure. At rest this is roughly the noise.
- *Pause* freezes the curve. Measuring continues.
- *Forget Wi-Fi* deletes the Wi-Fi data. The hotspot then opens again.

## Settings
In the *Live* tab below the curve.

| Everything saved | Something changed | Saved, but not active |
|---|---|---|
| <img src="bilder/web-einstellungen-en.png" alt="Threshold, hold time and tracking time, columns Learned and Custom, minus and plus buttons next to each custom value" width="250"> | <img src="bilder/web-einstellungen-geaendert-en.png" alt="Threshold changed, below it Not saved with the buttons Apply and Discard" width="250"> | <img src="bilder/web-einstellungen-inaktiv-en.png" alt="Learned is active, message Saved, but not active, with the button Activate custom" width="250"> |

**Switching:** Tap *Learned* or *Custom* at the top. The coloured column is active, the ESP32 triggers according to it. This takes effect at once and also after a restart.

**Changing:** In the *Custom* column with **−** and **+**, hold to keep counting. Or tap the number and type.

| Value | Step per tap |
|---|---|
| Threshold | 10 Pa |
| Hold time | 50 ms |
| Tracking time | 1 s |

As long as **“Not saved”** is shown below, the old value still applies.
- *Apply* (or Enter) saves.
  - If *Custom* is active, it says “In effect now”.
  - If *Learned* is active, it says **“Saved, but not active”**. With *Activate custom* the values take effect.
- *Discard* brings back the saved values.
- Values that are not allowed are rejected with a message.

The **?** next to each name opens a short explanation. Nothing changes on the ATtiny until it is programmed again.

### Learned and Custom
BaroBumper keeps two separate sets of three values each:

| Set | Who changes it |
|---|---|
| **Learned** | only [learning](#learning). It finds the threshold, hold time and tracking time are at their defaults. |
| **Custom** | only values entered by hand |

*Learned* can only be selected once something has been learned. A different hold time with the learned threshold: *Copy learned values to custom*, change it there, apply and activate *Custom*. The learned values are kept.

After an update from an older version, the previous values are under *Custom* and stay active, even if they were learned at some point. *Learned* is empty until you learn again.

Three values determine when the bumper triggers. Recommendation: [learn](#learning) the threshold and activate *Learned*, the other two are then at their defaults.

### Threshold (default 100 Pa, allowed 20 to 5000 Pa)
How far the pressure must rise above the zero point to trigger.

| | What happens in practice |
|---|---|
| **Low**, e.g. 30 Pa | Even a light touch triggers. But the robot may also stop without an obstacle: because of tall grass, bumps or vibration. |
| **High**, e.g. 1000 Pa | Only a strong push triggers. The robot pushes light obstacles along and presses harder before it stops. |
| **Signs of a wrong value** | Triggers without being touched → higher. Only triggers when the robot is already pushing → lower. |

It only becomes clear again below **half** the threshold. That way the output does not flutter when the pressure is right at the limit.

### Hold time (default 200 ms, allowed 0 to 5000 ms)
How long it stays “triggered” at least, even if the bump was shorter. 1000 ms are one second.

| | What happens in practice |
|---|---|
| **Short**, e.g. 0 ms | The bumper is clear again right after release. But the robot may miss a very short bump. |
| **Long**, e.g. 2000 ms | Even the shortest bump is noticed reliably. But the bumper still reports “triggered” for 2 seconds although the robot is already free. |
| **Signs of a wrong value** | The robot sometimes does not react to short bumps → longer. It still counts as blocked after backing off → shorter. |

If the hose stays pressed, it stays triggered, whatever the hold time.

### Tracking time of the zero point (default 10 s, allowed 5 to 3600 s)
The pressure in the hose also changes without a bump: the sun warms it, the weather changes, some air escapes. The zero point follows such slow changes. The tracking time says how slowly.

| | What happens in practice |
|---|---|
| **Short**, e.g. 5 s | Sun and weather are compensated quickly. But if the robot drives into something very slowly, BaroBumper takes it for weather and does not trigger. |
| **Long**, e.g. 300 s | Slow pushing is detected too. If the robot drives from the shade into the sun, it may trigger without an obstacle. |
| **Signs of a wrong value** | Triggers by itself in the sun → shorter. Slow pushing is not detected → longer. |

To give you an idea, calculated for a rigid, airtight hose and a threshold of 100 Pa: 1 °C more gives about 340 Pa. With a tracking time of 10 s, warming by more than about 2 °C per minute triggers, with 60 s already more than about 0.3 °C per minute. A soft hose expands a little, the real values still have to be measured.

### Rarely needed
These buttons are separate, below the table:
- **Copy learned values to custom**: overwrites all three custom values, after asking.
- **Reset custom to defaults**: resets all three custom values. *Learned* stays unchanged.
- **Set zero point again**: takes the current pressure as the pressure at rest. The hose must not be pressed. Helps if it keeps showing “triggered” after fast warming.
- **Serial output for every sample**: writes every reading to the USB port, for recording on a PC.

## Learning
The easiest way to a suitable threshold. The hose must be finished and airtight, with the sensor glued in, ideally already mounted on the robot.

The page guides you through four steps and always shows only the current one.

### Steps 1 and 2: Record

| Step 1 | Step 2: hands off | Step 2: press |
|---|---|---|
| <img src="bilder/web-lernen-start-en.png" alt="Step 1 of 4: choose the number of presses, Start" width="250"> | <img src="bilder/web-lernen-ruhe-en.png" alt="Step 2 of 4: Do not touch, 4 seconds left" width="250"> | <img src="bilder/web-lernen-druck-en.png" alt="Step 2 of 4: press 2 of 3, press now" width="250"> |

1. Choose **how many times** to press (1 to 8), then *Start*. Three to five make sense.
2. **Do not touch** the hose **for 5 seconds**. Zero point and noise are measured.
3. Press at **“press now”**, let go at **“let go”**. Each time at a different spot, also at the very end of the hose. **Press as lightly as the bumper should still trigger.** If you press hard, you get a bumper that only reacts to hard bumps.

The curve below shows the last 20 seconds with the zero point (green). Every press detected gets a dot with its number at its peak.

### Step 3: Select and set the threshold

| All presses trigger | One does not trigger |
|---|---|
| <img src="bilder/web-lernen-fertig-en.png" alt="Step 3 of 4: three presses with bars and a red line, threshold 204 Pa" width="250"> | <img src="bilder/web-lernen-warnung-en.png" alt="Threshold 380 Pa, press 2 does not trigger, warning below" width="250"> |

Every press has a bar. The **red line is the threshold**: if the bar reaches the line, it says “triggers” next to it, otherwise “no trigger”. If a press went wrong:
- **Untick it**: It does not count, but stays in the list.
- **Repeat** records just this press again: do not touch for 1 second, then press. Then it continues here. If it fails, the old value stays.
- **Delete** removes it. *Repeat* fills the empty place again.

**Threshold:** set it with the slider or with − and + (10 Pa per tap).
- It starts at **half the mean** of the ticked presses. 20 to 200 % of the mean are possible, the percentage is shown in small print below.
- To the left, a light touch triggers; to the right, only a strong push does.
- Once set by hand it stays, even if you change the ticks, as far as the range allows.
- To the left it only goes as far as the noise permits. It never goes above 5000 Pa.
- If a ticked press would not trigger, a warning appears. You can continue anyway.

*Pressure curve* at the very bottom unfolds the recorded curve.

Continue with *Test*. *Apply without test* works too. *Start over* discards all presses, after asking.

### Testing
In step 4 the new threshold applies at once, but **only temporarily**. Nothing is saved yet. The output behaves exactly as in normal operation.

| Step 4: test | After applying |
|---|---|
| <img src="bilder/web-lernen-test-en.png" alt="Step 4 of 4: triggered, below it the pressure curve with threshold line and red dots, slider for the threshold, last press, triggered 2 times and the Reset button" width="250"> | <img src="bilder/web-lernen-gespeichert-en.png" alt="Threshold 204 Pa is saved under Learned, but not active, button Activate learned" width="250"> |

- At the top it says **triggered** (red) or **clear** (green).
- **The curve** shows the last 20 seconds: blue the pressure, green the zero point, red the threshold. A **red dot** marks every time it triggered.
- **Changing the threshold:** with the slider, − or +. It takes effect at once, and the red line moves along, also across the presses already shown. So you can see right away which of them would trigger now. The red dots stay where it really triggered.
- *Last press*: how strong the last press was, even if it was not enough.
- *Triggered*: how often it has triggered since the start of the test. Feel free to push or shake the robot: the counter must not go up.
- **Reset** sets the counter and *Last press* to zero. Test, threshold and curve continue unchanged.

**Apply** saves the threshold under [Learned](#learned-and-custom), the custom values stay unchanged. If *Custom* is still active, the page asks. Only with **Activate learned** does the ESP32 permanently trigger according to the learned threshold.

**Back** ends the test and leads to step 3, the previous values apply again. This also happens by itself if **no page was connected for 60 seconds**, for example because the phone is off. A restart ends the test as well, and the recorded presses are lost.

### Messages

| Message | What to do |
|---|---|
| **Too unsteady** | The pressure varied by more than 40 Pa during the 5 s. Touch nothing, keep the robot still, *Try again*. |
| **It cannot go lower** | The threshold is as low as the noise allows. If that is still not sensitive enough: check that everything is [airtight](Troubleshooting.md#hose-and-readings). |
| **No press selected** | Tick at least one, otherwise there is no threshold to test or apply. |
| **Time is up** | No press was detected for 60 s, or it was not released. *Try again*, press a little harder. |
| **Sensor fault** | Check the wiring, see [Troubleshooting](Troubleshooting.md#sensor). |

While learning, the bumper keeps working with the active values and also triggers when you press.

Next: [Programming the ATtiny](ATtiny-en.md) or [Installation](Installation.md)
