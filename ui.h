#pragma once
#include <Arduino.h>
#include "input.h"
#include "touch.h"

// Screen state machine + rendering for the round 240x240 display.

void uiInit();                // power rails, backlight, display, saved settings
void uiBoot(const char* line1, const char* line2, uint16_t accentColor);
void uiStart();               // leave boot screen, show home menu
void uiOnEncoder(int delta);
void uiOnButton(ButtonEvent ev);
void uiOnTouch(const TouchEvent& ev);
void uiTick();                // timed transitions + redraw when needed
