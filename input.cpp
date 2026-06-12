#include "input.h"
#include "config.h"

// ---------------- Encoder (quadrature state-table decode) ----------------

static volatile int32_t sQSteps = 0;
static volatile uint8_t sPrevState = 0;

// Transition table: index = (previous_state << 2) | current_state
static const int8_t QTAB[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

static void IRAM_ATTR encoderISR() {
  uint8_t s = (uint8_t)((digitalRead(ENCODER_A_PIN) << 1) | digitalRead(ENCODER_B_PIN));
  sQSteps += QTAB[(sPrevState << 2) | s];
  sPrevState = s;
}

int encoderGetDelta() {
  static int32_t residual = 0;
  noInterrupts();
  int32_t q = sQSteps;
  sQSteps = 0;
  interrupts();
  residual += q * ENCODER_DIRECTION;
  int d = residual / ENCODER_STEPS_PER_DETENT;
  residual -= (int32_t)d * ENCODER_STEPS_PER_DETENT;
  return d;
}

// ---------------- Push button (debounced short/long press) ----------------

static bool     sBtnDown      = false;  // debounced state
static bool     sRawLast      = false;  // last raw reading
static bool     sLongFired    = false;
static uint32_t sBtnDownMs    = 0;
static uint32_t sRawChangeMs  = 0;

ButtonEvent buttonPoll() {
  uint32_t now = millis();
  bool raw = (digitalRead(ENCODER_SW_PIN) == LOW);

  // restart the stability timer on every raw transition; a state change is
  // only accepted once the contact has been stable for the full window
  if (raw != sRawLast) {
    sRawLast = raw;
    sRawChangeMs = now;
  }

  if (raw != sBtnDown && (now - sRawChangeMs) >= 40) {
    sBtnDown = raw;
    if (raw) {
      sBtnDownMs = now;
      sLongFired = false;
    } else if (!sLongFired) {
      return BTN_SHORT;
    }
  }

  if (sBtnDown && !sLongFired && (now - sBtnDownMs) >= LONG_PRESS_MS) {
    sLongFired = true;
    return BTN_LONG;
  }
  return BTN_NONE;
}

void inputInit() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(ENCODER_SW_PIN, INPUT_PULLUP);

  sPrevState = (uint8_t)((digitalRead(ENCODER_A_PIN) << 1) | digitalRead(ENCODER_B_PIN));
  attachInterrupt(digitalPinToInterrupt(ENCODER_A_PIN), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_B_PIN), encoderISR, CHANGE);
}
