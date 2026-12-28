# Programming the ATtiny

*Deutsch: [ATtiny bespielen](ATtiny.md)*

The ATtiny is a small chip with eight legs. In the robot it takes over the work of the ESP32: same sensor, same rules, same output, just without Wi-Fi. The ESP32 writes the firmware and the settings to it. You do not need a programmer.

> [!NOTE]
> Tested with a real ATtiny85-20PU: an empty socket is reported, the chip is detected and programmed, and afterwards the socket is at 0 V. **Not tested yet:** ATtiny45, a chip inserted the wrong way round, and the ATtiny without the ESP32. Pictures with simulated data.

## Before you start
1. Connect the socket as described in [Wiring, step 2](Wiring.md#2-esp32-with-attiny-socket).
2. [Learn](Operation.md#learning) the threshold. The ATtiny gets either the learned or the custom values, see [Learned and Custom](Operation.md#learned-and-custom). If nothing has been learned yet, the page asks.

## Programming

| 1. Insert the chip | 2. Running, about 4 seconds | 3. Done |
|---|---|---|
| <img src="bilder/web-attiny-start-en.png" alt="ATtiny tab before programming with a picture of the socket" width="250"> | <img src="bilder/web-attiny-laeuft-en.png" alt="Firmware is being written" width="250"> | <img src="bilder/web-attiny-fertig-en.png" alt="ATtiny85 is ready" width="250"> |

1. Put the chip into the socket: the **dot (pin 1)** belongs on the side with the wire to **IO26**. New chips have splayed legs, bend them together a little, carefully.
2. In the web interface open the **ATtiny** tab and select **Learned** or **Custom**. The set that is active on the ESP32 is preselected. Below it are exactly the values that will be written to the chip.
3. Optional *Check chip*: only reads which chip is inserted and writes nothing.
4. Tap **Program** and wait. Do not take the chip out.
5. When it says **“is ready”**, take the chip out and mark it.

The ESP32 verifies everything it writes and finally tests whether the chip runs. The socket only has power during the job, after that the chip can be removed at any time.

**Changed the values?** Just program it again, as often as needed. The ATtiny in the robot does not pick up changes on the ESP32 by itself.

## If it does not work

<img src="bilder/web-attiny-falschherum-en.png" alt="Error message: Chip the wrong way round?" width="250">

| Message | Meaning and remedy |
|---|---|
| **Chip the wrong way round?** | The voltage at the socket collapses. Check dot = pin 1, otherwise look for a short circuit. The ESP32 first switches on only a few milliamps to protect the chip. |
| **No chip found** | The chip is missing, the wrong way round, or a leg has no contact. Check the wires at pins 1, 5, 6 and 7. |
| **Wrong chip** | Only ATtiny85 and ATtiny45 work. Nothing was written. |
| **Verification failed** | The data read back differs from what was written. Check fit, wires and 100 nF, program again. Do not install the chip like this. |
| **Function test failed** | Check the wire from pin 3 to IO16, program again. |

After an interruption or power failure just program it again.

## How the chip behaves in the robot
- **At power-on** it briefly reports “triggered” until the zero point is known (about 0.2 s). The hose must not be pressed during that time.
- **Sensor missing or wire broken:** It reports “triggered” permanently and keeps looking for the sensor. It bridges dropouts below 0.1 s.
- **No valid values in the chip:** also “triggered” permanently. Program it again.
- **Firmware hangs:** The chip restarts itself after about 0.25 s.

Next: [Installation](Installation.md). Details about fuses and memory are in [Technical details](Technical-details.md#attiny).
