#include "touch.h"
#include "config.h"
#include <Wire.h>

static bool     sTouching   = false;
static bool     sMoved      = false;
static int      sDownX      = 0;
static int      sDownY      = 0;
static int      sLastY      = 0;
static uint32_t sDownMs     = 0;
static int      sMissCount  = 0;
static uint32_t sLastPollMs = 0;

static int i2cRead(uint8_t reg, uint8_t* buf, uint32_t len) {
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(true) != 0) return -1;
  Wire.requestFrom((int)TOUCH_I2C_ADDR, (int)len, (int)true);
  for (uint32_t i = 0; i < len && Wire.available(); i++) {
    buf[i] = Wire.read();
  }
  return 0;
}

static void i2cWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission(true);
}

// Reads the current touch point. Returns true while a finger is on the glass.
static bool readPoint(int* x, int* y) {
  // Registers from 0x02: FingerNum, XposH(+event), XposL, YposH, YposL
  uint8_t d[5] = {0};
  if (i2cRead(0x02, d, 5) != 0) return false;
  if (d[0] == 0) return false;
  int event = d[1] >> 6;  // 0 = down, 1 = up, 2 = contact
  if (event == 0 || event == 2) {
    *x = ((d[1] & 0x0F) << 8) | d[2];
    *y = ((d[3] & 0x0F) << 8) | d[4];
    return true;
  }
  return false;
}

void touchInit() {
  pinMode(TOUCH_INT, INPUT_PULLUP);
  pinMode(TOUCH_RST, OUTPUT);

  digitalWrite(TOUCH_RST, LOW);
  delay(5);
  digitalWrite(TOUCH_RST, HIGH);
  delay(50);

  Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
  i2cWriteReg(0xFE, 0x01);  // disable auto-sleep so polling keeps working
}

TouchEvent touchPoll() {
  TouchEvent ev;
  ev.type = TOUCH_NONE;
  ev.x = ev.y = ev.dragDy = 0;

  uint32_t now = millis();
  if (now - sLastPollMs < 10) return ev;
  sLastPollMs = now;

  int x = 0, y = 0;
  bool down = readPoint(&x, &y);

  if (down) {
    sMissCount = 0;
    if (!sTouching) {
      sTouching = true;
      sMoved = false;
      sDownX = x;
      sDownY = y;
      sLastY = y;
      sDownMs = now;
    } else {
      if (abs(x - sDownX) > 12 || abs(y - sDownY) > 12) sMoved = true;
      int dy = y - sLastY;
      if (sMoved && dy != 0) {
        ev.type = TOUCH_DRAG;
        ev.x = x;
        ev.y = y;
        ev.dragDy = dy;
        sLastY = y;
      }
    }
  } else if (sTouching) {
    // require a few consecutive empty reads to debounce release
    if (++sMissCount >= 3) {
      sTouching = false;
      if (!sMoved && (now - sDownMs) < 700) {
        ev.type = TOUCH_TAP;
        ev.x = sDownX;
        ev.y = sDownY;
      }
    }
  }
  return ev;
}
