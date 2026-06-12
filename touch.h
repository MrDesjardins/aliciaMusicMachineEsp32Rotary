#pragma once
#include <Arduino.h>

// CST816D capacitive touch driver (polled over I2C, no library needed).
// Produces high-level events: taps and vertical drags.

enum TouchEventType {
  TOUCH_NONE = 0,
  TOUCH_TAP,    // quick press + release without movement (x/y = press position)
  TOUCH_DRAG,   // finger moving while down (dragDy = vertical delta since last event)
};

struct TouchEvent {
  TouchEventType type;
  int x;
  int y;
  int dragDy;
};

void touchInit();
TouchEvent touchPoll();
