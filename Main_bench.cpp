#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"
#include "rgb.h"

// ============================================================
// LAB BENCH PSU - RP2040 / Arduino-Pico (Earle Philhower)
//
// STAGE: ADC DIAGNOSTIC BASELINE
//
// Active inputs:
//   GP26 / ADC0 = sense signal from the analog hardware
//   GP27 / ADC1 = Op-B signal through the 10k/20k divider
//
// Disabled in this stage:
//   GP28 / ADC2 PSU voltage divider
//   current calculation, current-limit classification, short detection
//   buzzer alarm and load-state RGB indication
//
// IMPORTANT:
// This firmware is monitor-only. It does not control the MOSFET gate,
// PWM, or the analog LM324 current-limit circuit.
// ============================================================

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ------------------------- ADC data -------------------------
uint16_t rawSense = 0;
uint16_t rawOpB = 0;

float senseAdcVoltage = 0.0f;
float opBAdcVoltage = 0.0f;
float opBOutputEstimateVoltage = 0.0f;

// ============================================================
// ADC READOUT
// ============================================================

// Discard the first conversion after selecting a channel, then average
// several samples. This reduces channel-switch settling artefacts.
// Values remain raw/voltage diagnostics; they are NOT current in amps.
uint16_t readAverageADC(uint8_t pin) {
  (void)analogRead(pin);

  uint32_t sum = 0;
  for (uint8_t i = 0; i < ADC_SAMPLES; ++i) {
    sum += analogRead(pin);
    delayMicroseconds(ADC_SAMPLE_DELAY_US);
  }

  return static_cast<uint16_t>(sum / ADC_SAMPLES);
}

float adcRawToVolts(uint16_t raw) {
  return (static_cast<float>(raw) * ADC_REFERENCE_V) / ADC_MAX_COUNT;
}

void sampleAdcInputs() {
  rawSense = readAverageADC(PIN_ADC_SENSE);
  rawOpB = readAverageADC(PIN_ADC_OPB);

  senseAdcVoltage = adcRawToVolts(rawSense);
  opBAdcVoltage = adcRawToVolts(rawOpB);

  // This estimate is valid only if the physical 10k/20k Op-B divider
  // described in config.h is actually installed.
  opBOutputEstimateVoltage = opBAdcVoltage / OPB_DIVIDER_RATIO;
}

// ============================================================
// OLED ADC DIAGNOSTIC SCREEN
// ============================================================

void drawDashboard() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_5x8_tf);

  u8g2.setCursor(0, 8);
  u8g2.print(F("ADC TEST - GP28 DIV OFF"));
  u8g2.drawHLine(0, 11, 128);

  u8g2.setCursor(0, 22);
  u8g2.print(F("SENSE GP26: "));
  u8g2.print(rawSense);

  u8g2.setCursor(0, 32);
  u8g2.print(F("SENSE V: "));
  u8g2.print(senseAdcVoltage, 3);
  u8g2.print(F("V"));

  u8g2.setCursor(0, 42);
  u8g2.print(F("OPB GP27: "));
  u8g2.print(rawOpB);

  u8g2.setCursor(0, 52);
  u8g2.print(F("OPB ADC: "));
  u8g2.print(opBAdcVoltage, 3);
  u8g2.print(F("V"));

  u8g2.setCursor(0, 62);
  u8g2.print(F("CC REF~ "));
  u8g2.print(opBOutputEstimateVoltage, 3);
  u8g2.print(F("V"));

  u8g2.sendBuffer();
}

// ============================================================
// SETUP & LOOP
// ============================================================

void setup() {
  analogReadResolution(12);

  // Keep the buzzer silent during ADC diagnosis.
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);

  // RGB startup self-test only. No current/fault classification yet.
  pinMode(PIN_RGB_R, OUTPUT);
  pinMode(PIN_RGB_G, OUTPUT);
  pinMode(PIN_RGB_B, OUTPUT);
  rgbOff();

  // I2C OLED
  Wire.setSDA(PIN_OLED_SDA);
  Wire.setSCL(PIN_OLED_SCL);
  Wire.begin();

  u8g2.begin();
  u8g2.setBusClock(400000);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 24, "LAB BENCH PSU");
  u8g2.drawStr(0, 40, "ADC DIAGNOSTIC");
  u8g2.sendBuffer();

  rgbStartupTest();
  rgbOff();
}

void loop() {
  sampleAdcInputs();
  drawDashboard();
  delay(SAMPLE_INTERVAL_MS);
}
