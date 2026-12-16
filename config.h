#pragma once

// ============================================================
// LAB BENCH PSU - Raspberry Pi Pico / RP2040
// config.h  (Pin + Kalibrasi digabung)
// ============================================================

// -------------------- Analog Inputs (ADC) --------------------
#define PIN_ADC_SENSE   26   // ADC0 / GP26 : tegangan sense shunt R050
#define PIN_ADC_OPB     27   // ADC1 / GP27 : output Op-B setelah divider
#define PIN_ADC_PSU     28   // ADC2 / GP28 : tegangan output PSU

// -------------------- OLED I2C (SSD1306) ---------------------
#define PIN_OLED_SDA     4
#define PIN_OLED_SCL     5

// -------------------- Buzzer ---------------------------------
#define PIN_BUZZER      15

// -------------------- RGB Common Anode -----------------------
// Aktif LOW (LOW = nyala, HIGH = mati)
#define PIN_RGB_R       18
#define PIN_RGB_G       17
#define PIN_RGB_B       16

// ============================================================
// KALIBRASI & KONSTANTA HARDWARE
// ============================================================

// RP2040 ADC 12-bit
constexpr float ADC_REFERENCE_V     = 3.3f;
constexpr float ADC_MAX_COUNT       = 4095.0f;
constexpr uint8_t ADC_SAMPLES       = 12;
constexpr uint32_t ADC_SAMPLE_DELAY_US = 250;

// Shunt R050 (0.05 ohm)
constexpr float SHUNT_RESISTANCE_OHM = 0.05f;

// Divider Op-B → ADC1
// Op-B OUT -- 10k --+-- ADC
//                  |
//                 20k
//                  |
//                 GND
// Rasio = 20/(10+20) = 0.666667
constexpr float OPB_DIVIDER_R_TOP_OHM    = 10000.0f;
constexpr float OPB_DIVIDER_R_BOTTOM_OHM = 20000.0f;
constexpr float OPB_DIVIDER_RATIO =
    OPB_DIVIDER_R_BOTTOM_OHM /
    (OPB_DIVIDER_R_TOP_OHM + OPB_DIVIDER_R_BOTTOM_OHM);

// ============================================================
// CATATAN PENTING - LM324
// ============================================================
// LM324 dengan VCC 5V TIDAK rail-to-rail.
// Output high maksimal biasanya hanya \~3.5V – 3.8V.
// Setelah divider 10k/20k → ADC melihat \~2.3V – 2.53V.
//
// Karena itu SET_CURRENT_A_PER_OPB_V HARUS dikalibrasi ulang
// setelah rangkaian final (bukan pakai nilai Nano lama).
//
// Cara kalibrasi:
// 1. Putar pot ke posisi maksimum
// 2. Ukur tegangan aktual di output Op-B (sebelum divider)
// 3. Ukur arus aktual yang dihasilkan
// 4. SET_CURRENT_A_PER_OPB_V = Arus_aktual / Tegangan_OpB
// ============================================================

// Nilai awal (masih dari konversi Nano lama). WAJIB diganti setelah kalibrasi!
constexpr float SET_CURRENT_A_PER_OPB_V = 1023.0f / (102.0f * 5.0f);  // ≈ 2.006

// Divider tegangan PSU
// Nilai awal: 20.5V → 3.2V  → 6.40625
// Ganti setelah diukur dengan multimeter:
// PSU_DIVIDER_RATIO = V_PSU_aktual / V_ADC2_aktual
constexpr float PSU_DIVIDER_RATIO = 6.40625f;

// Ambang indikator arus (berdasarkan set current dari Op-B)
constexpr float CURRENT_FLOW_MIN_A       = 0.05f;  // Di bawah ini dianggap READY/no-load
constexpr float CURRENT_WARNING_PERCENT  = 0.80f;  // Kuning mulai pada 80%
constexpr float LIMIT_ALARM_PERCENT      = 0.95f;  // Wilayah current limit

// Deteksi dugaan short: current limit + tegangan output kolaps.
// PERHATIAN: ambang absolut ini bersifat sementara. Pada set tegangan
// output <= nilai ini, beban normal bisa salah terdeteksi sebagai short.
// Kalibrasi/ubah sesuai rentang tegangan kerja PSU.
constexpr float SHORT_VOLTAGE_THRESHOLD_V = 1.00f;

// Timing
constexpr uint32_t SAMPLE_INTERVAL_MS     = 30;
constexpr uint32_t LED_BLINK_INTERVAL_MS  = 650;
constexpr uint8_t  BEEP_BURST_COUNT       = 5;
constexpr uint32_t BEEP_DURATION_MS       = 100;
constexpr uint32_t BEEP_GAP_MS            = 120;
constexpr uint32_t BEEP_GROUP_PAUSE_MS    = 800;
constexpr uint16_t BEEP_FREQUENCY_HZ      = 4200;
