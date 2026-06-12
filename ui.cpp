#include "ui.h"
#include "config.h"
#include "net.h"
#include <Arduino_GFX_Library.h>
#include <Preferences.h>

// ============================ Display ============================

static Arduino_ESP32SPI* sBus = nullptr;
static Arduino_GFX*      sPanel = nullptr;
static Arduino_Canvas*   sCanvas = nullptr;
static Arduino_GFX*      g = nullptr;   // draw target (canvas if available)
static bool sUseCanvas = false;

static Preferences sPrefs;

// ============================ State ============================

enum Screen {
  SC_HOME,
  SC_TRACKS,
  SC_DEVICES,
  SC_BRIGHT,
  SC_RESULT,   // success / info confirmation, auto-dismisses
  SC_ERROR,    // play failed, tap to retry
};

static Screen   sScreen = SC_HOME;
static bool     sDirty = true;

static int      sHomeSel = 0;       // 0=tracks 1=device 2=brightness
static int      sTrackSel = 0;
static int      sDevSel = 0;
static int      sLastPlayed = -1;
static String   sActiveDevice = "";
static int      sBrightness = 160;  // 0..255
static int      sDragAccum = 0;

static int      sPendingPlayIdx = -1;
static Screen   sResultReturnTo = SC_HOME;
static uint32_t sResultUntil = 0;
static bool     sResultOk = true;
static String   sResultLine1, sResultLine2;

// Pressing the glass clicks the knob switch, so one physical click produces
// BOTH a button event and a touch tap. After a screen transition we ignore
// inputs briefly so the leftover event can't act on the new screen.
static uint32_t sInputLockUntil = 0;

static void lockInput() {
  sInputLockUntil = millis() + 350;
}

static bool inputLocked() {
  return millis() < sInputLockUntil;
}

// ============================ Helpers ============================

static int wrapIndex(int v, int count) {
  if (count <= 0) return 0;
  return ((v % count) + count) % count;
}

static void applyBrightness() {
  if (sBrightness < MIN_BRIGHTNESS) sBrightness = MIN_BRIGHTNESS;
  if (sBrightness > 255) sBrightness = 255;
  ledcWrite(TFT_BL, sBrightness);
}

static void flush() {
  if (sUseCanvas) sCanvas->flush();
}

// Track names come as filenames: strip extension, show '_' as spaces
static String prettyName(const String& raw) {
  String s = raw;
  int dot = s.lastIndexOf('.');
  if (dot > 0 && (int)s.length() - dot <= 5) s = s.substring(0, dot);
  s.replace("_", " ");
  return s;
}

// Truncate so the string fits maxW pixels at the given text size
static String fitText(const String& s, uint8_t size, int maxW) {
  int charW = 6 * size;
  int maxChars = maxW / charW;
  if (maxChars < 4) maxChars = 4;
  if ((int)s.length() <= maxChars) return s;
  return s.substring(0, maxChars - 2) + "..";
}

static void drawCentered(const String& s, int cy, uint8_t size, uint16_t color) {
  g->setTextSize(size);
  g->setTextColor(color);
  int16_t bx, by;
  uint16_t bw, bh;
  g->getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
  g->setCursor(120 - bw / 2 - bx, cy - bh / 2 - by);
  g->print(s);
}

// Top header: title + (optional) back chevron. Tapping the top area = back.
static void drawHeader(const char* title, bool withBack) {
  String t(title);
  g->setTextSize(1);
  int16_t bx, by;
  uint16_t bw, bh;
  g->getTextBounds(t, 0, 0, &bx, &by, &bw, &bh);
  // y=32: low enough that the round bezel overhang doesn't cover it
  int tx = 120 - bw / 2;
  if (withBack) {
    int cx = tx - 14;
    g->drawLine(cx, 32, cx + 6, 26, COL_DIM);
    g->drawLine(cx, 32, cx + 6, 38, COL_DIM);
    g->drawLine(cx + 1, 32, cx + 7, 26, COL_DIM);
    g->drawLine(cx + 1, 32, cx + 7, 38, COL_DIM);
  }
  g->setTextColor(COL_DIM);
  g->setCursor(tx, 32 - bh / 2 - by);
  g->print(t);
}

// ============================ Icons ============================

static void drawPlayIcon(int x, int y, uint16_t c) {
  g->fillTriangle(x - 6, y - 9, x - 6, y + 9, x + 9, y, c);
}

static void drawSpeakerIcon(int x, int y, uint16_t c) {
  g->fillRect(x - 9, y - 4, 6, 9, c);
  g->fillTriangle(x - 4, y, x + 3, y - 9, x + 3, y + 9, c);
  g->drawCircle(x + 3, y, 7, c);   // sound wave (clipped look is fine)
  g->drawCircle(x + 3, y, 10, c);
}

static void drawSunIcon(int x, int y, uint16_t c) {
  g->fillCircle(x, y, 5, c);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4.0f;
    int x1 = x + (int)(8 * cosf(a));
    int y1 = y + (int)(8 * sinf(a));
    int x2 = x + (int)(11 * cosf(a));
    int y2 = y + (int)(11 * sinf(a));
    g->drawLine(x1, y1, x2, y2, c);
  }
}

// ============================ Screens ============================

static void renderBoot(const char* line1, const char* line2, uint16_t accent) {
  g->fillScreen(COL_BG);
  g->fillArc(120, 120, 119, 115, 135, 405, COL_DIMMER);
  g->fillArc(120, 120, 119, 115, 250, 290, accent);
  drawCentered("AUDIOBOOKS", 78, 2, COL_ACCENT);
  drawCentered(String(line1), 122, 2, COL_TEXT);
  drawCentered(String(line2), 152, 1, COL_DIM);
  flush();
}

static void renderHome() {
  g->fillScreen(COL_BG);
  drawCentered("AUDIOBOOKS", 30, 1, COL_DIM);
  g->fillCircle(120, 42, 3, netIsConnected() ? COL_OK : COL_ERR);

  static const char* labels[3] = { "Tracks", "Device", "Brightness" };
  for (int i = 0; i < 3; i++) {
    int y = 75 + i * 45;
    bool sel = (i == sHomeSel);
    if (sel) {
      g->fillRoundRect(20, y - 20, 200, 40, 20, COL_PILL);
      g->drawRoundRect(20, y - 20, 200, 40, 20, COL_ACCENT);
    }
    uint16_t iconCol = sel ? COL_ACCENT : COL_DIM;
    uint16_t textCol = sel ? COL_TEXT : COL_DIM;
    if (i == 0) drawPlayIcon(62, y, iconCol);
    if (i == 1) drawSpeakerIcon(60, y, iconCol);
    if (i == 2) drawSunIcon(62, y, iconCol);
    g->setTextSize(2);
    g->setTextColor(textCol);
    g->setCursor(84, y - 7);
    g->print(labels[i]);
  }

  if (sActiveDevice.length() > 0) {
    drawCentered(fitText(sActiveDevice, 1, 130), 216, 1, COL_DIM);
  }
  flush();
}

// Wheel list: selected item centered in a pill, neighbours above/below.
static void renderList(const char* title, String* items, int count, int sel,
                       int markIdx, bool prettify) {
  g->fillScreen(COL_BG);
  drawHeader(title, true);

  if (count == 0) {
    drawCentered("Empty list", 110, 2, COL_DIM);
    drawCentered("Tap to refresh", 145, 1, COL_DIM);
    flush();
    return;
  }

  // selection pill
  g->fillRoundRect(10, 102, 220, 36, 18, COL_PILL);
  g->drawRoundRect(10, 102, 220, 36, 18, COL_ACCENT);

  // available text width per row, limited by the circle's edge
  static const int rowMaxW[4] = { 204, 210, 195, 150 };

  // top row (-3) is omitted: that space belongs to the header/back area
  for (int off = -2; off <= 3; off++) {
    int idx = sel + off;
    if (count > 6) {
      idx = wrapIndex(idx, count);
    } else if (idx < 0 || idx >= count) {
      continue;
    }
    int y = 120 + off * 30;
    int maxW = rowMaxW[abs(off)];
    String name = prettify ? prettyName(items[idx]) : items[idx];

    uint8_t size;
    uint16_t color;
    if (off == 0) {
      // selected row: big if it fits, otherwise drop a size so it stays whole
      size = ((int)name.length() * 12 <= maxW) ? 2 : 1;
      color = COL_TEXT;
    } else {
      size = 1;
      color = (abs(off) <= 2) ? COL_DIM : COL_DIMMER;
    }
    String shown = fitText(name, size, maxW);
    drawCentered(shown, y, size, color);

    if (idx == markIdx) {
      int dotX = 120 - ((int)shown.length() * 6 * size) / 2 - 8;
      g->fillCircle(dotX, y, 3, COL_ACCENT);
    }
  }

  // scroll position arc on the right edge
  if (count > 5) {
    g->fillArc(120, 120, 119, 115, -50, 50, COL_DIMMER);
    float span = max(10.0f, 100.0f / count);
    float a0 = -50.0f + (100.0f - span) * ((float)sel / (count - 1));
    g->fillArc(120, 120, 119, 115, a0, a0 + span, COL_ACCENT);
  }

  drawCentered(String(sel + 1) + "/" + String(count), 227, 1, COL_DIM);
  flush();
}

static void renderBright() {
  g->fillScreen(COL_BG);
  drawHeader("BRIGHTNESS", true);

  float frac = (float)sBrightness / 255.0f;
  g->fillArc(120, 120, 116, 106, 135, 405, COL_DIMMER);
  if (frac > 0.01f) {
    g->fillArc(120, 120, 116, 106, 135, 135 + 270.0f * frac, COL_ACCENT);
  }

  int pct = (sBrightness * 100 + 127) / 255;
  drawCentered(String(pct) + "%", 112, 5, COL_TEXT);
  drawCentered("turn or swipe", 162, 1, COL_DIM);
  drawCentered("press to save", 176, 1, COL_DIM);
  flush();
}

static void renderSending(const String& name) {
  g->fillScreen(COL_BG);
  g->fillArc(120, 120, 119, 115, 135, 405, COL_DIMMER);
  g->fillArc(120, 120, 119, 115, 200, 340, COL_ACCENT);
  drawCentered("Sending...", 100, 2, COL_TEXT);
  drawCentered(fitText(prettyName(name), 1, 180), 135, 1, COL_DIM);
  flush();
}

static void renderResult() {
  g->fillScreen(COL_BG);
  uint16_t col = sResultOk ? COL_OK : COL_ERR;
  g->drawCircle(120, 70, 24, col);
  g->drawCircle(120, 70, 23, col);
  if (sResultOk) {
    g->drawLine(109, 70, 117, 79, col);
    g->drawLine(110, 70, 118, 79, col);
    g->drawLine(117, 79, 132, 61, col);
    g->drawLine(118, 79, 133, 61, col);
  } else {
    g->drawLine(111, 61, 129, 79, col);
    g->drawLine(112, 61, 130, 79, col);
    g->drawLine(129, 61, 111, 79, col);
    g->drawLine(130, 61, 112, 79, col);
  }
  drawCentered(sResultLine1, 122, 2, COL_TEXT);
  drawCentered(fitText(sResultLine2, 1, 190), 150, 1, COL_DIM);
  flush();
}

static void renderError() {
  g->fillScreen(COL_BG);
  uint16_t col = COL_ERR;
  g->drawCircle(120, 66, 22, col);
  g->drawCircle(120, 66, 21, col);
  drawCentered("!", 66, 3, col);
  drawCentered("Play failed", 112, 2, COL_TEXT);
  drawCentered("Check server & WiFi", 138, 1, COL_DIM);
  drawCentered("Tap to retry", 168, 1, COL_TEXT);
  drawCentered("hold knob = cancel", 184, 1, COL_DIM);
  flush();
}

static int activeDeviceIndex() {
  for (int i = 0; i < gDeviceCount; i++) {
    if (gDevices[i] == sActiveDevice) return i;
  }
  return -1;
}

static void render() {
  switch (sScreen) {
    case SC_HOME:    renderHome(); break;
    case SC_TRACKS:  renderList("TRACKS", gTracks, gTrackCount, sTrackSel, sLastPlayed, true); break;
    case SC_DEVICES: renderList("DEVICE", gDevices, gDeviceCount, sDevSel, activeDeviceIndex(), false); break;
    case SC_BRIGHT:  renderBright(); break;
    case SC_RESULT:  renderResult(); break;
    case SC_ERROR:   renderError(); break;
  }
}

// ============================ Actions ============================

static void showResult(bool ok, const String& l1, const String& l2, Screen returnTo) {
  sResultOk = ok;
  sResultLine1 = l1;
  sResultLine2 = l2;
  sResultReturnTo = returnTo;
  sResultUntil = millis() + RESULT_SCREEN_MS;
  sScreen = SC_RESULT;
  lockInput();
  sDirty = true;
}

static void playTrack(int idx) {
  if (idx < 0 || idx >= gTrackCount) return;
  sPendingPlayIdx = idx;
  renderSending(gTracks[idx]);

  bool ok = netConnect(10000) && netSendPlay(gTracks[idx], sActiveDevice);
  if (ok) {
    sLastPlayed = idx;
    sPrefs.putInt("lastPlayed", idx);
    sPrefs.putInt("trackIdx", idx);
    showResult(true, "Playing", prettyName(gTracks[idx]), SC_TRACKS);
  } else {
    sScreen = SC_ERROR;
    lockInput();
    sDirty = true;
  }
}

static void chooseDevice(int idx) {
  if (idx < 0 || idx >= gDeviceCount) return;
  sActiveDevice = gDevices[idx];
  sPrefs.putInt("deviceIdx", idx);
  sPrefs.putString("deviceName", sActiveDevice);
  showResult(true, "Device set", sActiveDevice, SC_HOME);
}

static void saveBrightness() {
  sPrefs.putInt("brightness", sBrightness);
}

static void refreshLists() {
  renderSending("Refreshing lists");
  bool ok = netConnect(10000);
  if (ok) {
    netFetchTracks();
    netFetchDevices();
    if (gTrackCount > 0) sTrackSel = wrapIndex(sTrackSel, gTrackCount);
    if (gDeviceCount > 0) sDevSel = wrapIndex(sDevSel, gDeviceCount);
  }
  sDirty = true;
}

static void enterHomeItem(int item) {
  sDragAccum = 0;
  if (item == 0) {
    if (gTrackCount > 0) sTrackSel = wrapIndex(sTrackSel, gTrackCount);
    sScreen = SC_TRACKS;
  } else if (item == 1) {
    sDevSel = 0;
    for (int i = 0; i < gDeviceCount; i++) {
      if (gDevices[i] == sActiveDevice) { sDevSel = i; break; }
    }
    sScreen = SC_DEVICES;
  } else {
    sScreen = SC_BRIGHT;
  }
  lockInput();
  sDirty = true;
}

static void goBack() {
  switch (sScreen) {
    case SC_BRIGHT:
      saveBrightness();
      sScreen = SC_HOME;
      break;
    case SC_TRACKS:
    case SC_DEVICES:
      sScreen = SC_HOME;
      break;
    case SC_ERROR:
      sPendingPlayIdx = -1;
      sScreen = SC_TRACKS;
      break;
    case SC_RESULT:
      sScreen = sResultReturnTo;
      break;
    default:
      break;
  }
  sDragAccum = 0;
  lockInput();
  sDirty = true;
}

// ============================ Input handlers ============================

void uiOnEncoder(int delta) {
  if (delta == 0) return;
  switch (sScreen) {
    case SC_HOME:
      sHomeSel = wrapIndex(sHomeSel + delta, 3);
      break;
    case SC_TRACKS:
      if (gTrackCount > 0) sTrackSel = wrapIndex(sTrackSel + delta, gTrackCount);
      break;
    case SC_DEVICES:
      if (gDeviceCount > 0) sDevSel = wrapIndex(sDevSel + delta, gDeviceCount);
      break;
    case SC_BRIGHT:
      sBrightness += delta * 8;
      applyBrightness();
      break;
    default:
      return;
  }
  sDirty = true;
}

void uiOnButton(ButtonEvent ev) {
  if (inputLocked()) return;
  if (ev == BTN_SHORT) {
    switch (sScreen) {
      case SC_HOME:    enterHomeItem(sHomeSel); break;
      case SC_TRACKS:
        if (gTrackCount == 0) refreshLists();
        else playTrack(sTrackSel);
        break;
      case SC_DEVICES:
        if (gDeviceCount == 0) refreshLists();
        else chooseDevice(sDevSel);
        break;
      case SC_BRIGHT:  saveBrightness(); goBack(); break;
      case SC_ERROR:   if (sPendingPlayIdx >= 0) playTrack(sPendingPlayIdx); break;
      case SC_RESULT:  goBack(); break;
    }
  } else if (ev == BTN_LONG) {
    goBack();
  }
}

static void handleListTap(const TouchEvent& ev, int count, bool isTracks) {
  if (ev.y < 48) { goBack(); return; }
  if (count == 0) { refreshLists(); return; }

  int& sel = isTracks ? sTrackSel : sDevSel;

  // map tap to the nearest list row (rows are 30 px apart, centered on 120)
  int off = (ev.y - 120 + (ev.y >= 120 ? 15 : -15)) / 30;
  if (off < -2) off = -2;
  if (off > 3) off = 3;

  if (off == 0) {
    // center pill = activate
    if (isTracks) playTrack(sel);
    else chooseDevice(sel);
  } else {
    sel = wrapIndex(sel + off, count);
    sDirty = true;
  }
}

void uiOnTouch(const TouchEvent& ev) {
  if (inputLocked()) return;
  if (ev.type == TOUCH_TAP) {
    switch (sScreen) {
      case SC_HOME:
        if (ev.y >= 55 && ev.y < 98)       { sHomeSel = 0; enterHomeItem(0); }
        else if (ev.y >= 98 && ev.y < 143) { sHomeSel = 1; enterHomeItem(1); }
        else if (ev.y >= 143 && ev.y < 188){ sHomeSel = 2; enterHomeItem(2); }
        break;
      case SC_TRACKS:  handleListTap(ev, gTrackCount, true); break;
      case SC_DEVICES: handleListTap(ev, gDeviceCount, false); break;
      case SC_BRIGHT:
        if (ev.y < 48) { goBack(); }
        else { saveBrightness(); goBack(); }
        break;
      case SC_ERROR:
        if (ev.y < 60) goBack();
        else if (sPendingPlayIdx >= 0) playTrack(sPendingPlayIdx);
        break;
      case SC_RESULT:
        goBack();
        break;
    }
  } else if (ev.type == TOUCH_DRAG) {
    if (sScreen == SC_TRACKS || sScreen == SC_DEVICES) {
      int count = (sScreen == SC_TRACKS) ? gTrackCount : gDeviceCount;
      if (count == 0) return;
      int& sel = (sScreen == SC_TRACKS) ? sTrackSel : sDevSel;
      sDragAccum += ev.dragDy;
      while (sDragAccum <= -30) { sel = wrapIndex(sel + 1, count); sDragAccum += 30; sDirty = true; }
      while (sDragAccum >= 30)  { sel = wrapIndex(sel - 1, count); sDragAccum -= 30; sDirty = true; }
    } else if (sScreen == SC_BRIGHT) {
      sBrightness -= ev.dragDy;   // drag up = brighter
      applyBrightness();
      sDirty = true;
    }
  }
}

// ============================ Lifecycle ============================

void uiInit() {
  // LCD power rails must be on before the panel responds
  pinMode(LCD_PWR_EN1, OUTPUT);
  pinMode(LCD_PWR_EN2, OUTPUT);
  digitalWrite(LCD_PWR_EN1, HIGH);
  digitalWrite(LCD_PWR_EN2, HIGH);
  delay(20);

  sPrefs.begin("audiobook", false);
  sBrightness = sPrefs.getInt("brightness", 160);
  sTrackSel = sPrefs.getInt("trackIdx", 0);
  sLastPlayed = sPrefs.getInt("lastPlayed", -1);
  sActiveDevice = sPrefs.getString("deviceName", "");

  ledcAttach(TFT_BL, 5000, 8);
  applyBrightness();

  sBus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, GFX_NOT_DEFINED, FSPI, true);
  sPanel = new Arduino_GC9A01(sBus, TFT_RST, 0 /* rotation */, true /* IPS */);
  sCanvas = new Arduino_Canvas(240, 240, sPanel);

  if (sCanvas->begin()) {
    g = sCanvas;
    sUseCanvas = true;
  } else {
    // not enough RAM for a framebuffer: draw straight to the panel
    Serial.println("Canvas alloc failed, drawing direct");
    sPanel->begin();
    g = sPanel;
    sUseCanvas = false;
  }
  g->fillScreen(COL_BG);
  flush();
}

void uiBoot(const char* line1, const char* line2, uint16_t accentColor) {
  renderBoot(line1, line2, accentColor);
}

void uiStart() {
  if (gTrackCount > 0) {
    sTrackSel = wrapIndex(sTrackSel, gTrackCount);
    if (sLastPlayed >= gTrackCount) sLastPlayed = -1;
  } else {
    sTrackSel = 0;
    sLastPlayed = -1;
  }
  if (sActiveDevice.length() == 0 && gDeviceCount > 0) {
    sActiveDevice = gDevices[0];
  }
  sScreen = SC_HOME;
  sDirty = true;
  uiTick();
}

void uiTick() {
  if (sScreen == SC_RESULT && millis() > sResultUntil) {
    sScreen = sResultReturnTo;
    sDirty = true;
  }
  if (sDirty) {
    sDirty = false;
    render();
  }
}
