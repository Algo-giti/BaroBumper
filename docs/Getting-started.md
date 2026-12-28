# Getting started

*Deutsch: [Inbetriebnahme](Inbetriebnahme.md)*

From a blank ESP32 to the first pressure curve on your phone. You need the ESP32, a USB cable that carries data, a PC and a phone.

> [!NOTE]
> The pictures show the real web interface with **simulated data**. Flashing and measuring work on real hardware. The Wi-Fi setup has not been checked with different phones yet.

## Step 1: Prepare the programs on the PC
1. Install [Visual Studio Code](https://code.visualstudio.com/).
2. In VS Code, click *Extensions* on the left, search for **PlatformIO IDE** and install it. Then restart VS Code.
3. Get the project: on the GitHub page *Code → Download ZIP* and unpack it, or `git clone`.
4. In VS Code choose *File → Open Folder* and select the folder **BaroBumper** (the one with the file `platformio.ini`).

**Linux only:** Your user must be allowed to access the USB port. Run `sudo usermod -aG dialout $USER` once, then log out and in again.

## Step 2: Flash
There are **two** parts, both are needed:

| Part | Command | In VS Code (alien head on the left → *esp32dev*) |
|---|---|---|
| Firmware: measures and triggers | `pio run -t upload` | *General → Upload* |
| Web interface: the pages for the phone | `pio run -t uploadfs` | *Platform → Upload Filesystem Image* |

1. Plug the ESP32 into the PC over USB. The sensor may already be connected, but does not have to be.
2. Start *Upload*. The first time, PlatformIO downloads a lot from the internet, which takes much longer than later on. Wait for **SUCCESS**.
3. Start *Upload Filesystem Image* and wait for **SUCCESS** again.

The commands in the second column also work in the terminal of VS Code (*Terminal → New Terminal*). If `pio` is unknown there, open the terminal with the PlatformIO icon in the bottom bar.

- **Flash both parts after every update.** Otherwise firmware and web interface do not match.
- Wi-Fi data and settings are kept.
- If there are problems: [Troubleshooting](Troubleshooting.md#flashing).

### Check
In VS Code open *General → Monitor* (or `pio device monitor`) and press **RST** on the board. Lines starting with `#` appear, for example:
```
# Wi-Fi: no credentials stored
# Hotspot: "BaroBumper" (open) active, IP 192.168.4.1, setup http://192.168.4.1/setup.html
# BMP280 found, normal mode, osrs x1/x1, IIR off, t_sb 0.5 ms
```
If it says `BMP280 not found`, the sensor is missing or a wire is in the wrong place. Close the monitor before flashing again, it occupies the port.

## Step 3: Connect the sensor
Unplug USB and connect the BMP280 as described in [Wiring, step 1](Wiring.md#1-esp32-with-bmp280). Then plug USB in again. From now on a USB power supply is enough.

## Step 4: Set up Wi-Fi
At the first start the ESP32 opens its own Wi-Fi, so that you can tell it about your home Wi-Fi.

| Tap the network, enter the password | Saved, the ESP32 restarts |
|---|---|
| <img src="bilder/web-wlan-einrichten-en.png" alt="Setup page with a list of the Wi-Fi networks found and a password field" width="300"> | <img src="bilder/web-wlan-gespeichert-en.png" alt="Message after saving" width="300"> |

1. In the Wi-Fi settings of your phone, select **BaroBumper**. It is open, there is no password.
2. The setup page opens by itself. If not: tap the notice “Sign in to network” or open `http://192.168.4.1/setup.html` in the browser.
   If the phone asks whether to stay connected without internet: **Yes**.
3. Tap your own Wi-Fi, enter the password, *Save and restart*. If it is not in the list: *Search again*, or type in the name.
4. Connect the phone to your home Wi-Fi again and open **`http://barobumper.local/`**.

- **The name is not found?** Some Android phones do not know `.local`. Use the IP address then. You find it in the router or in the serial monitor (`# Wi-Fi: connected, IP …`).
- **The hotspot is back after about 15 seconds?** Then the password was wrong or the Wi-Fi not in reach. Just enter it again.
- The ESP32 only supports **2.4 GHz** Wi-Fi.
- It also works **without any home Wi-Fi**: stay in the Wi-Fi “BaroBumper” and open `http://192.168.4.1/`.

> The hotspot is open and the transfer is not encrypted. While it is running, anyone in range can read along or enter a Wi-Fi. So do the setup at home and without delay.

> [!WARNING]
> The web interface and API have **no access protection**. Anyone on the same network can change values and program the ATtiny. So only use it on your own network and do not expose it to the internet.

## Step 5: First test
<img src="bilder/web-live-frei-en.png" alt="Live view: state clear, pressure curve with one press on the hose" width="300">

1. **connected** is shown at the top right, and below it **clear** in large letters.
2. *Pressure* shows the air pressure, roughly 95,000 to 103,000 Pa. It is lower in the mountains.
3. *Sample rate* is about 166 per second.
4. Blow gently on the hole of the sensor: the curve twitches.
5. With the hose: press, and the display changes to **triggered**.

If something does not work, see [Troubleshooting](Troubleshooting.md). Otherwise continue with [Operation](Operation.md).
