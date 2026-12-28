# Installation

*Deutsch: [Einbau im Roboter](Einbau.md)*

Applies to any robot with a bumper input for a switch to ground. The example [Ardumower PCB 1.4](Ardumower-PCB-1.4-en.md) shows the details for one particular controller.

> [!CAUTION]
> **Risk of injury.** Before any work, switch the robot off and disconnect the battery. On robot mowers, **remove the blades** for all tests. BaroBumper is a hobby project, **not a certified safety device** and no substitute for the protective devices of the robot, such as the stop button.

> [!NOTE]
> **These instructions have not been tried out with a finished hose and on a robot yet.**

## 1. Hose and holder
- The **hose** is printed in soft **TPU 75A** and is hollow, the **holder** behind it is printed in rigid **PETG**. The shape depends on the robot. Print files will follow.
- The hose goes on the outside of the robot, where it hits obstacles first.
- Apart from the opening for the sensor it must be airtight all round. Printed walls often are not quite, in that case print more wall lines.
- The holder gives the hose the firm surface it is squeezed against. But it must not squeeze the hose at rest.

## 2. Glue in the sensor
- The BMP280 sits in a recess that is connected to the air space inside the hose. The small hole in the sensor must stay open.
- **Keep the air space small:** in a large space the pressure spreads out and the signal gets weaker.
- Fix the sensor with **hot glue** and seal the opening with it.

> [!TIP]
> **The tricky part is sealing around the wires.** Fine channels easily remain between wires that lie close together, and air escapes through them. So spread the wires apart and embed each one in glue all round. **Two-part silicone** is probably an option too, but has not been tried here yet. Do not use acetic-cure silicone, it attacks metal.

**Check for leaks** (*Live* tab, ESP32 with the sensor glued in): press the hose and hold it for a few seconds.
- **Airtight:** The pressure stays up and returns to the old value on release.
- **Leaking:** The pressure drops while you are still pressing and falls below the old value on release.

## 3. Learn and program
With the hose fully mounted, [learn](Operation.md#learning) the threshold, then [program the ATtiny](ATtiny-en.md). Only then does the electronics go into the robot.

## 3.3 V supply
ATtiny and BMP280 together need about **5 mA at 3.3 V**. The bumper input itself cannot supply that: its pull-up usually gives far less than 1 mA.

- The controller has a 3.3 V output: check whether it can take another 5 mA.
- There is only 5 V or battery voltage: put a small 3.3 V regulator in between that suits the input voltage.
- **Never apply 5 V directly** to the BMP280.
- The ground must be the same as at the bumper input.

For testing, the **ESP32 with a USB power bank** works. A [3.3 V pin header](Wiring.md#33-v-supply-later-instead-of-usb) is planned for it later. With Wi-Fi it needs much more current than the ATtiny. **Never connect it together with USB, only 3.3 V, not 5 V.**

## 4. Connect to the bumper input
1. **Measure first** as described in [Wiring, step 3](Wiring.md#3-esp32-at-the-bumper-input): signal to ground about 3.3 V.
2. Switch the robot off.
3. Connect:

| Robot | ATtiny | ESP32 |
|---|---|---|
| GND | pin 4 | GND |
| bumper input (signal) | pin 3 | IO17 |

If there are separate inputs for left and right, connect the output to only **one** of them. If each side is to be detected separately, you need two complete setups: hose, sensor and chip for each.

## 5. Set up the controller
The bumper must be enabled in the controller. BaroBumper behaves like a **switch to ground** that closes when pressed: pressed = LOW. Nothing needs to be inverted for that.

Some controllers ignore the bumper for a short time after starting to drive. That is usually intended.

## 6. Test before first use
Blades removed (if any), robot jacked up or in an open area:
1. Switch on without touching the hose.
2. While it is driving, press the hose in several places, including both ends. The robot must react every time.
3. **Unplug the sensor**: The robot must see “bumper pressed” and must not drive on normally.
4. One lap in the sun and one over uneven ground. If it triggers without an obstacle, see [Settings](Operation.md#settings).

> **No power, no report:** If only the supply of the BaroBumper fails, the input is no longer reliably pulled to ground. The robot may then see “clear” although the bumper is dead. So secure the connectors well and repeat step 2 regularly.
