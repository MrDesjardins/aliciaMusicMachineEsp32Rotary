#pragma once
#include <Arduino.h>

// Rotary encoder (quadrature, interrupt-driven) + knob push button.

enum ButtonEvent {
  BTN_NONE = 0,
  BTN_SHORT,  // quick press = select / confirm
  BTN_LONG,   // hold = back
};

void inputInit();
int encoderGetDelta();    // detents turned since last call (+ = clockwise)
ButtonEvent buttonPoll();
