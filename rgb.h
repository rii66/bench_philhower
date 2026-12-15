#pragma once

#include <Arduino.h>
#include "config.h"

// ============================================================
// RGB Common Anode - Raspberry Pi Pico / RP2040
// Active LOW: LOW = ON, HIGH = OFF
//
// Pin mapping:
//   R = GP16
//   G = GP17
//   B = GP18
// ============================================================

inline void setRGB(bool r, bool g, bool b) {
  digitalWrite(PIN_RGB_R, r ? LOW : HIGH);
  digitalWrite(PIN_RGB_G, g ? LOW : HIGH);
  digitalWrite(PIN_RGB_B, b ? LOW : HIGH);
}

inline void rgbOff() {
  setRGB(false, false, false);
}

// Operational PSU indicator colors (Common Anode, active LOW).
inline void rgbReady() {
  setRGB(false, true, false);       // Green: ready / no significant load
}

inline void rgbLightLoad() {
  setRGB(false, false, true);       // Blue: light current
}

inline void rgbHeavyLoad(bool on) {
  if (on) setRGB(true, true, false); // Yellow: heavy current
  else rgbOff();
}

inline void rgbFault() {
  setRGB(true, false, false);       // Red: suspected short / output collapse
}

// Startup self-test sequence.
// Each color is displayed for RGB_STARTUP_STEP_MS.
// This tests the LED channels only, not the PSU protection hardware.
constexpr uint16_t RGB_STARTUP_STEP_MS = 300;

inline void rgbStartupTest() {
  setRGB(true, false, false);    // Red
  delay(RGB_STARTUP_STEP_MS);

  setRGB(false, true, false);    // Green
  delay(RGB_STARTUP_STEP_MS);

  setRGB(false, false, true);    // Blue
  delay(RGB_STARTUP_STEP_MS);

  setRGB(true, false, true);     // Purple / Magenta (R + B)
  delay(RGB_STARTUP_STEP_MS);

  setRGB(true, true, false);     // Yellow (R + G)
  delay(RGB_STARTUP_STEP_MS);

  rgbOff();
}
