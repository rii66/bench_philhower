#pragma once

// ============================================================
// LAB BENCH PSU - Raspberry Pi Pico / RP2040
// Diagnostic baseline: verify ADC0 (sense) and ADC1 (Op-B).
//
// GP28 / PSU voltage-divider measurement is intentionally disabled.
// No current/short classification is enabled until the analog
// sense path and the hardware limiter have been verified.
// ============================================================

// -------------------- Analog Inputs (ADC) --------------------
#define PIN_ADC_SENSE   26   // ADC0 / GP26 : sense input from hardware
#define PIN_ADC_OPB     27   // ADC1 / GP27 : Op-B output through 10k/20k divider

// GP28 / ADC2 PSU voltage-divider path is disabled for this stage.
// #define PIN_ADC_PSU    28

// -------------------- OLED I2C (SSD1306) ---------------------
#define PIN_OLED_SDA     4
#define PIN_OLED_SCL     5

// -------------------- Buzzer ---------------------------------
#define PIN_BUZZER      15

// -------------------- RGB Common Anode -----------------------
// Active LOW (LOW = ON, HIGH = OFF)
#define PIN_RGB_R       18
#define PIN_RGB_G       17
#define PIN_RGB_B       16

// ============================================================
// ADC DIAGNOSTIC SETTINGS
// ============================================================

// RP2040 ADC 12-bit. 3.3V is a nominal reference; verify/calibrate
// against a meter before converting ADC volts into engineering units.
constexpr float ADC_REFERENCE_V        = 3.3f;
constexpr float ADC_MAX_COUNT           = 4095.0f;
constexpr uint8_t ADC_SAMPLES           = 16;
constexpr uint32_t ADC_SAMPLE_DELAY_US  = 100;

// ============================================================
// OP-B DIVIDER (KEPT; THIS IS NOT THE DISABLED PSU DIVIDER)
// ============================================================
//
// Op-B OUT -- 10k --+-- GP27 / ADC1
//                  |
//                 20k
//                  |
//                 GND
//
// Ratio = Vadc / Vopb = 20k / (10k + 20k) = 0.666667.
// Keep this only if these exact resistors are physically installed.
// The display shows both ADC1 voltage and reconstructed Op-B voltage.

constexpr float OPB_DIVIDER_R_TOP_OHM    = 10000.0f;
constexpr float OPB_DIVIDER_R_BOTTOM_OHM = 20000.0f;
constexpr float OPB_DIVIDER_RATIO =
    OPB_DIVIDER_R_BOTTOM_OHM /
    (OPB_DIVIDER_R_TOP_OHM + OPB_DIVIDER_R_BOTTOM_OHM);

// ============================================================
// RESERVED HARDWARE VALUES — NOT USED IN DIAGNOSTIC MODE
// ============================================================

// R050 shunt. Do not calculate current from this alone until
// GP26's actual connection, amplifier gain, and offset are confirmed.
constexpr float SHUNT_RESISTANCE_OHM = 0.05f;

// Intentionally removed from the active diagnostic firmware:
// - SET_CURRENT_A_PER_OPB_V (old Nano-derived, unverified scale)
// - PSU_DIVIDER_RATIO / GP28 voltage measurement
// - current warning/limit thresholds
// - voltage-collapse / suspected-short threshold

// OLED refresh interval.
constexpr uint32_t SAMPLE_INTERVAL_MS = 100;
