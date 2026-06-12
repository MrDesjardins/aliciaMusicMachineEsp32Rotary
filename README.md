# Audiobook Knob

A little rotary remote control for your audiobook server, running on the
**ELECROW CrowPanel 1.28" HMI ESP32 Rotary Display** (round 240x240 touch
screen with a turnable knob).

Turn the knob to scroll through your audiobooks, press it to play one on your
Google Home. You can also pick which speaker to use and adjust the screen
brightness. Everything works with both the knob and the touch screen.

The device talks to the same server as the original audiobook remote
(`http://10.0.0.181:8801`). The server does the actual casting to Google Home.

---

## 1. One-time setup (Arduino IDE)

### a) Install the ESP32 boards

1. Open Arduino IDE (version 2.x recommended).
2. Go to **File > Preferences** and check that you can install board packages.
3. Go to **Tools > Board > Boards Manager**, search for **esp32**.
4. Install **"esp32" by Espressif Systems** (version 3.x).

### b) Install the libraries

Go to **Sketch > Include Library > Manage Libraries** (or the books icon on
the left side), then search for and install these **two** libraries:

| Search for | Install this one | What it's for |
|---|---|---|
| `GFX Library for Arduino` | **GFX Library for Arduino** by *Moon On Our Nation* | The round display |
| `ArduinoJson` | **ArduinoJson** by *Benoit Blanchon* | Reading the server's answers |

That's all. WiFi, HTTP, touch, and the knob are handled by code that's
already included in this project — no other libraries needed.

### c) Set your WiFi

1. In this folder, copy `secrets.template.h` to a new file called `secrets.h`
   (if `secrets.h` already exists you can just edit it).
2. Put your WiFi name and password in it:

```cpp
static const char* WIFI_SSID = "MyWifiName";
static const char* WIFI_PASS = "MyWifiPassword";
```

If your server is not at `http://10.0.0.181:8801`, change `SERVER_URL` at the
top of `config.h`.

### d) Select the board settings

Plug in the device with USB-C, then in the **Tools** menu set:

| Setting | Value |
|---|---|
| Board | **ESP32S3 Dev Module** |
| Port | **COM4** (or whichever port shows up) |
| USB CDC On Boot | **Enabled** |
| Flash Size | **16MB (128Mb)** |
| PSRAM | **OPI PSRAM** |
| Partition Scheme | Default (or any 16MB option) |

Leave everything else at its default value.

---

## 2. Upload

### Easy way: the upload script

Just double-click **`upload.bat`** in this folder. It compiles the code and
flashes it to the device on COM4.

Or run it from PowerShell for more options:

```powershell
.\upload.ps1                 # compile + upload to COM4
.\upload.ps1 -Port COM7      # device is on a different port
.\upload.ps1 -CompileOnly    # just check the code compiles, don't upload
.\upload.ps1 -Monitor        # upload, then show the device's log output
```

The script uses `arduino-cli`, the command-line tool that ships **inside the
Arduino IDE** (at `...\Arduino IDE\resources\app\lib\backend\resources\`).
It's the exact same compiler and flasher the IDE uses when you click Upload —
the script just calls it directly with the right board settings
(`esp32:esp32:esp32s3` with OPI PSRAM, 16MB flash, USB CDC on), so you don't
have to remember the Tools menu values.

### Manual way: the Arduino IDE

1. Open `main.ino` in the Arduino IDE (it will open the whole folder as one
   sketch).
2. Check the Tools menu settings from step 1d.
3. Click the **Upload** button (right arrow).

Either way, when it finishes the screen shows **AUDIOBOOKS**, connects to
WiFi, and loads your track list from the server.

> If the upload doesn't start, hold the **BOOT** button on the device while
> it says "Connecting...", then release it.

---

## 3. How to use it

| Action | What it does |
|---|---|
| **Turn the knob** | Move up/down in lists, change brightness |
| **Press the knob** | Select / confirm / play |
| **Hold the knob** (~1 sec) | Go back |
| **Tap an item** | Select it (tap the middle item to play it) |
| **Tap the top of the screen** | Go back |
| **Swipe up/down** | Scroll lists, change brightness |

### The screens

- **Home** - three choices: **Tracks**, **Device**, **Brightness**. The name
  of the current speaker is shown at the bottom. The little dot at the top is
  green when WiFi is connected.
- **Tracks** - scroll through your audiobooks, the selected one sits in the
  middle. The orange dot marks the last one you played. Press or tap to play.
- **Device** - pick which Google Home speaker to use. The orange dot marks
  the active one. Your choice is remembered after power off.
- **Brightness** - turn the knob (or swipe up/down) to adjust, press to save.

If playing fails (server off, WiFi dropped) you get an error screen — tap it
to retry, or hold the knob to cancel.

---

## 4. Troubleshooting

| Problem | Fix |
|---|---|
| Screen stays black | Check Tools > PSRAM = OPI PSRAM and re-upload. Also try unplugging/replugging power. |
| "WiFi failed" at startup | Check the name/password in `secrets.h`. The device only supports 2.4 GHz WiFi. |
| "Server unreachable" | Make sure the audiobook server is running and `SERVER_URL` in `config.h` has the right IP. Tap the screen to retry. |
| Empty track list | Tap the screen on the empty list to refresh it. |
| Knob scrolls 2 items per click | In `config.h`, change `ENCODER_STEPS_PER_DETENT` from 4 to 8. |
| Need 2 clicks to move 1 item | In `config.h`, change `ENCODER_STEPS_PER_DETENT` from 4 to 2. |
| Knob scrolls the wrong way | In `config.h`, change `ENCODER_DIRECTION` from 1 to -1. |
| Want to see what's happening | Open **Tools > Serial Monitor** at 115200 baud — the device logs WiFi, server calls, and errors there. |

---

## Files in this project

| File | What it is |
|---|---|
| `main.ino` | Startup + main loop |
| `config.h` | All settings: pins, server address, colors, tweaks |
| `secrets.h` | Your WiFi name/password (not committed to git) |
| `ui.cpp / ui.h` | The screens and navigation |
| `net.cpp / net.h` | WiFi + talking to the server |
| `touch.cpp / touch.h` | Touch screen driver (CST816D) |
| `input.cpp / input.h` | Rotary knob + button driver |
| `upload.ps1 / upload.bat` | One-click compile + upload script |
