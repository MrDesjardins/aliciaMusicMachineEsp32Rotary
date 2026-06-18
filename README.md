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

## 1. One-time setup

### a) Install the Arduino IDE

Install **Arduino IDE 2.x**. That's the only prerequisite — you do **not**
need to install boards or libraries manually. This project includes a
`sketch.yaml` file that tells the IDE (and the upload script) which ESP32
core and libraries to use. They are downloaded automatically on the first
compile.

### b) Set your WiFi

1. In this folder, copy `secrets.template.h` to a new file called `secrets.h`
   (if `secrets.h` already exists you can just edit it).
2. Put your WiFi name and password in it:

```cpp
static const char* WIFI_SSID = "MyWifiName";
static const char* WIFI_PASS = "MyWifiPassword";
```

If your server is not at `http://10.0.0.181:8801`, change `SERVER_URL` at the
top of `config.h`.

### c) Board settings (Arduino IDE only)

If you upload through the Arduino IDE, plug in the device and pick the
serial **Port** under **Tools**. The other board settings (ESP32-S3, OPI
PSRAM, 16 MB flash, USB CDC on boot) come from `sketch.yaml` — you don't
need to set them by hand.

If you use **`upload.bat`** instead, you can skip this step entirely.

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
Arduino IDE**. It reads `sketch.yaml` for board settings and library
versions, so a fresh clone works on any machine after installing the IDE.

The first compile downloads the ESP32 core and libraries (~100 MB). Later
compiles are much faster.

### Manual way: the Arduino IDE

1. Open `main.ino` in the Arduino IDE (it will open the whole folder as one
   sketch).
2. Pick the serial port under **Tools > Port**.
3. Click **Upload**. The first build downloads dependencies from
   `sketch.yaml` automatically.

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
| `Arduino_GFX_Library.h: No such file` | Make sure you're on Arduino IDE 2.x and compiling this sketch (which includes `sketch.yaml`). Don't install libraries manually into a different sketchbook folder. |
| Screen stays black | Re-upload using `upload.bat` or the IDE. Also try unplugging/replugging power. |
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
| `sketch.yaml` | Board + library versions (auto-installed on first compile) |
| `main.ino` | Startup + main loop |
| `config.h` | All settings: pins, server address, colors, tweaks |
| `secrets.h` | Your WiFi name/password (not committed to git) |
| `ui.cpp / ui.h` | The screens and navigation |
| `net.cpp / net.h` | WiFi + talking to the server |
| `touch.cpp / touch.h` | Touch screen driver (CST816D) |
| `input.cpp / input.h` | Rotary knob + button driver |
| `upload.ps1 / upload.bat` | One-click compile + upload script |
