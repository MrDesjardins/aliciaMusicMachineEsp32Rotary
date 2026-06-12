#pragma once

// ============================================================
//  Audiobook Knob - configuration
//  Hardware: ELECROW CrowPanel 1.28" HMI ESP32-S3 Rotary Display
// ============================================================

// ---------- Server ----------
// The backend that knows how to cast to Google Home.
// Endpoints: GET /list, GET /listdevices, POST /play
#define SERVER_URL "http://10.0.0.181:8801"

// ---------- Display (GC9A01, SPI) ----------
#define TFT_SCLK 10
#define TFT_MOSI 11
#define TFT_DC    3
#define TFT_CS    9
#define TFT_RST  14
#define TFT_BL   46   // backlight (PWM)

// LCD power rails - must be driven HIGH before the panel works
#define LCD_PWR_EN1 1   // LCD 3V3 rail
#define LCD_PWR_EN2 2   // LED anode rail

// ---------- Touch (CST816D, I2C) ----------
#define TOUCH_SDA  6
#define TOUCH_SCL  7
#define TOUCH_INT  5
#define TOUCH_RST 13
#define TOUCH_I2C_ADDR 0x15

// ---------- Rotary encoder ----------
#define ENCODER_A_PIN  45
#define ENCODER_B_PIN  42
#define ENCODER_SW_PIN 41
// Quadrature sub-steps produced by one physical "click" of the knob.
// If one click moves the list by TWO items  -> set this to 8 (or 4 -> 8).
// If you need TWO clicks to move ONE item   -> set this to 2.
#define ENCODER_STEPS_PER_DETENT 4
// Set to -1 if rotating clockwise moves the selection the wrong way.
#define ENCODER_DIRECTION 1

// ---------- Limits ----------
#define MAX_TRACKS  250
#define MAX_DEVICES  20

// ---------- Behaviour ----------
#define LONG_PRESS_MS      600   // hold the knob this long = "back"
#define RESULT_SCREEN_MS  2200   // how long confirmations stay on screen
#define MIN_BRIGHTNESS      10   // never let the screen go fully dark

// ---------- Theme (RGB565) ----------
#define COL_BG        0x0000   // black
#define COL_TEXT      0xFFFF   // white
#define COL_DIM       0x8410   // mid gray
#define COL_DIMMER    0x39E7   // dark gray
#define COL_ACCENT    0xFD20   // amber
#define COL_PILL      0x2104   // very dark gray (selection pill)
#define COL_OK        0x07E0   // green
#define COL_ERR       0xF800   // red
