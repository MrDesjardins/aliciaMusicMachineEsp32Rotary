/*
 * Audiobook Knob
 * --------------
 * Remote control for the audiobook server (which casts to Google Home),
 * running on the ELECROW CrowPanel 1.28" HMI ESP32-S3 Rotary Display.
 *
 * Controls:
 *   - turn knob ......... move selection / adjust brightness
 *   - press knob ........ select / confirm
 *   - hold knob ......... go back
 *   - tap screen ........ select item (tap top of screen = back)
 *   - swipe up/down ..... scroll lists / adjust brightness
 *
 * See README.md for library install + board setup instructions.
 */

#include "config.h"
#include "input.h"
#include "touch.h"
#include "net.h"
#include "ui.h"

// Boot-time error prompt. Returns true = retry, false = skip.
static bool waitRetryOrSkip(const char* message) {
  uiBoot(message, "tap = retry   hold knob = skip", COL_ERR);
  while (true) {
    TouchEvent t = touchPoll();
    if (t.type == TOUCH_TAP) return true;
    ButtonEvent b = buttonPoll();
    if (b == BTN_SHORT) return true;
    if (b == BTN_LONG) return false;
    delay(10);
  }
}

static void bootSequence() {
  while (true) {
    uiBoot("Connecting WiFi", netSsid(), COL_ACCENT);
    if (!netConnect(15000)) {
      if (waitRetryOrSkip("WiFi failed")) continue;
      return;
    }

    uiBoot("Loading tracks", "from server...", COL_ACCENT);
    bool okTracks = netFetchTracks();

    uiBoot("Loading devices", "from server...", COL_ACCENT);
    netFetchDevices();

    if (!okTracks) {
      if (waitRetryOrSkip("Server unreachable")) continue;
      return;
    }
    return;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nAudiobook Knob starting...");

  uiInit();
  inputInit();
  touchInit();

  bootSequence();
  uiStart();
}

void loop() {
  int d = encoderGetDelta();
  if (d != 0) uiOnEncoder(d);

  ButtonEvent b = buttonPoll();
  if (b != BTN_NONE) uiOnButton(b);

  TouchEvent t = touchPoll();
  if (t.type != TOUCH_NONE) uiOnTouch(t);

  uiTick();
  delay(5);
}
