#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"
#include "rgb.h"

// ============================================================
// LAB BENCH PSU - Raspberry Pi Pico / RP2040
// Display : U8G2_SSD1306_128X64_NONAME_F_HW_I2C
//
// MCU hanya membaca & menampilkan.
// Current limit tetap dikendalikan secara analog oleh Op-Amp.
// ============================================================

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ------------------------- Data ADC -------------------------
uint16_t rawSense = 0;
uint16_t rawOpB   = 0;
uint16_t rawPsu   = 0;

float senseVoltage    = 0.0f;
float opBAdcVoltage   = 0.0f;
float opBOutputVoltage = 0.0f;
float psuAdcVoltage   = 0.0f;

float real_v  = 0.0f;   // Tegangan PSU
float real_c  = 0.0f;   // Arus aktual
float set_cur = 0.0f;   // Set current dari Op-B

bool limitActive = false;
bool warningActive = false;
bool currentFlow = false;
bool shortSuspected = false;

// -------------------- Alarm state ---------------------------
bool beepIsOn        = false;
bool beepSequenceStarted = false;
uint8_t beepCount = 0;
uint32_t lastBeepMillis  = 0;
uint32_t beepStartMillis = 0;

bool ledIsOn         = false;
uint32_t lastBlinkMillis = 0;

// ============================================================
// BAGIAN 1 - ADC & PERHITUNGAN
// ============================================================

uint16_t readAverageADC(uint8_t pin) {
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

void readAndCalculate() {
  rawSense = readAverageADC(PIN_ADC_SENSE);
  rawOpB   = readAverageADC(PIN_ADC_OPB);
  rawPsu   = readAverageADC(PIN_ADC_PSU);

  senseVoltage     = adcRawToVolts(rawSense);
  opBAdcVoltage    = adcRawToVolts(rawOpB);
  psuAdcVoltage    = adcRawToVolts(rawPsu);

  // Kembalikan tegangan sebelum divider
  opBOutputVoltage = opBAdcVoltage / OPB_DIVIDER_RATIO;

  // Arus aktual
  real_c = senseVoltage / SHUNT_RESISTANCE_OHM;

  // Set current
  set_cur = opBOutputVoltage * SET_CURRENT_A_PER_OPB_V;

  // Tegangan PSU
  real_v = psuAdcVoltage * PSU_DIVIDER_RATIO;

  // Hindari nilai negatif
  if (real_c  < 0.0f) real_c  = 0.0f;
  if (set_cur < 0.0f) set_cur = 0.0f;
  if (real_v  < 0.0f) real_v  = 0.0f;

  // Klasifikasi arus untuk indikator RGB.
  currentFlow = (real_c >= CURRENT_FLOW_MIN_A);
  warningActive = (set_cur > CURRENT_FLOW_MIN_A) &&
                  (real_c >= (set_cur * CURRENT_WARNING_PERCENT));

  // Current limit adalah indikasi monitor, bukan kendali proteksi.
  limitActive = (set_cur > CURRENT_FLOW_MIN_A) &&
                (real_c >= (set_cur * LIMIT_ALARM_PERCENT));

  // Dugaan short hanya jika current limit tercapai DAN tegangan output kolaps.
  // Ambang tegangan absolut bersifat sementara; lihat config.h.
  shortSuspected = limitActive &&
                   (real_v <= SHORT_VOLTAGE_THRESHOLD_V);
}

// ============================================================
// BAGIAN 3 - OLED DASHBOARD
// ============================================================

void drawDashboard() {
  u8g2.clearBuffer();

  // Baris atas: SET & OUT current
  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.setCursor(0, 9);
  u8g2.print(F("SET "));
  u8g2.print(set_cur, 2);
  u8g2.print(F("A"));

  u8g2.setCursor(68, 9);
  u8g2.print(F("OUT "));
  u8g2.print(real_c, 2);
  u8g2.print(F("A"));

  u8g2.drawHLine(0, 13, 128);

  // Tegangan besar di tengah
  u8g2.setFont(u8g2_font_logisoso24_tn);
  u8g2.setCursor(0, 46);
  u8g2.print(real_v, 2);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(108, 44, "V");

  u8g2.drawHLine(0, 51, 128);

  // Status
  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.setCursor(0, 62);
  if (shortSuspected) {
    u8g2.print(F("SHORT? CHECK LOAD"));
  } else if (limitActive) {
    u8g2.print(F("CURRENT LIMIT"));
  } else if (warningActive) {
    u8g2.print(F("HEAVY LOAD"));
  } else if (currentFlow) {
    u8g2.print(F("LIGHT LOAD"));
  } else {
    u8g2.print(F("READY"));
  }

  u8g2.sendBuffer();
}

// ============================================================
// BAGIAN 4 - ALARM (Buzzer + RGB)
// ============================================================

void handleAlarm() {
  const uint32_t now = millis();

  // ---------- RGB ----------
  if (shortSuspected) {
    rgbFault();                     // Merah stabil untuk dugaan short
  } else if (warningActive) {
    if (now - lastBlinkMillis >= LED_BLINK_INTERVAL_MS) {
      ledIsOn = !ledIsOn;
      lastBlinkMillis = now;
    }
    rgbHeavyLoad(ledIsOn);          // Kuning berkedip lambat
  } else if (currentFlow) {
    rgbLightLoad();                 // Biru: arus ringan
    ledIsOn = false;
  } else {
    rgbReady();                     // Hijau: ready / no-load
    ledIsOn = false;
  }

  // ---------- Buzzer: 5 beep berulang hanya untuk dugaan short ----------
  if (!shortSuspected) {
    if (beepIsOn) {
      noTone(PIN_BUZZER);
    }
    beepIsOn = false;
    beepSequenceStarted = false;
    beepCount = 0;
  } else {
    // Akhiri beep yang sedang berbunyi.
    if (beepIsOn && (now - beepStartMillis >= BEEP_DURATION_MS)) {
      noTone(PIN_BUZZER);
      beepIsOn = false;
      ++beepCount;
      lastBeepMillis = now;
    }

    // Jeda antar-beep, atau jeda lebih panjang setelah beep ke-5.
    if (!beepIsOn) {
      const uint32_t waitMs = (beepCount >= BEEP_BURST_COUNT)
                                  ? BEEP_GROUP_PAUSE_MS
                                  : BEEP_GAP_MS;

      // Mulai kelompok pertama langsung saat short terdeteksi.
      if (!beepSequenceStarted ||
          (now - lastBeepMillis >= waitMs)) {
        if (beepCount >= BEEP_BURST_COUNT) {
          beepCount = 0;
        }

        tone(PIN_BUZZER, BEEP_FREQUENCY_HZ);
        beepIsOn = true;
        beepSequenceStarted = true;
        beepStartMillis = now;
      }
    }
  }
}

// ============================================================
// SETUP & LOOP
// ============================================================

void setup() {
  analogReadResolution(12);

  // Buzzer
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);

  // RGB Common Anode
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

  // Splash screen
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 24, "LAB BENCH PSU");
  u8g2.drawStr(0, 40, "RP2040 / Pico");
  u8g2.sendBuffer();

  // RGB startup self-test: merah, hijau, biru, ungu, kuning
  rgbStartupTest();
}

void loop() {
  readAndCalculate();
  handleAlarm();
  drawDashboard();
  delay(SAMPLE_INTERVAL_MS);
}
