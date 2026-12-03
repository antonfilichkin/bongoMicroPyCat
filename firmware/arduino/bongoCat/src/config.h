#pragma once
#include <Arduino.h>

// ============================================================
// BongoCat Config — Seeed Studio XIAO ESP32C3
// ============================================================

// --- Hardware I2C ---
constexpr int      I2C_SDA_PIN      = 6;         // D4 / SDA
constexpr int      I2C_SCL_PIN      = 7;         // D5 / SCL
constexpr uint32_t I2C_FREQ_HZ      = 400000;    // 400 KHz Fast-mode

// --- OLED Display (0.96" SSD1306 128x64) ---
constexpr uint8_t  OLED_I2C_ADDR    = 0x3C;
constexpr uint16_t DISPLAY_WIDTH    = 128;
constexpr uint16_t DISPLAY_HEIGHT   = 64;
constexpr uint8_t  DISPLAY_CONTRAST = 255;
constexpr uint8_t  DISPLAY_ROTATE   = 0;         // 0 = normal, 2 = 180 deg

// --- Touch Inputs (TTP223 — Active HIGH, CMOS push-pull) ---
// Leave solder pads A & B open on TTP223 and power from 3V3 only.
// Never use D0/GPIO2, D8/GPIO8 or D9/GPIO9: they are boot strapping pins and
// GPIO2/GPIO9 must be HIGH at reset, while an idle TTP223 holds its line LOW.
// Only GPIO0-5 can wake the ESP32-C3 from deep sleep, so the two game pads
// under the display get those; Menu/Info cannot wake the device.
constexpr int      TOUCH_L_PIN      = 3;         // D1 — under display, left  (wakes)
constexpr int      TOUCH_R_PIN      = 5;         // D3 — under display, right (wakes)
constexpr int      TOUCH_MENU_PIN   = 20;        // D7 — top edge, left:  game menu
constexpr int      TOUCH_INFO_PIN   = 10;        // D10 — top edge, right: info screen

// Set true for TTP223 (active HIGH), false for mechanical switches (INPUT_PULLUP, active LOW)
constexpr bool     TOUCH_ACTIVE_HIGH        = true;
constexpr uint32_t BUTTON_DEBOUNCE_DELAY_MS = 20;   // used only when TOUCH_ACTIVE_HIGH == false
constexpr uint32_t TAP_TIMEOUT_MS           = 400;  // <= 400 ms = tap, > 400 ms = hold

// --- Battery sense ---
// 2 x 200k divider from BAT+ to GND, midpoint to D2/A2 (ADC1, not a strapping pin).
constexpr bool     BATTERY_SENSE_ENABLED = true;
constexpr int      BATTERY_ADC_PIN       = 4;     // D2 / A2 / GPIO4
constexpr float    BATTERY_DIVIDER       = 2.0f;  // (R_top + R_bottom) / R_bottom
constexpr float    BATTERY_CALIBRATION   = 1.0f;  // multimeter reading / displayed reading
constexpr uint16_t BATTERY_MIN_VALID_MV  = 2500;  // below this: no divider / no battery

// --- Status LED (none fitted; set a GPIO to enable) ---
constexpr int      LED_PIN          = -1;
constexpr bool     LED_ACTIVE_LOW   = true;

// --- Frame Pacing ---
constexpr uint32_t TARGET_FRAME_MS  = 20;        // ~50 FPS loop

// --- Wireless OTA (WiFi AP + HTTP /update + ArduinoOTA) ---
constexpr bool     OTA_ENABLED        = true;
constexpr char     OTA_SSID[]         = "BongoCat";
constexpr char     OTA_PASSWORD[]     = "bongocat123"; // min 8 chars
constexpr char     OTA_HOSTNAME[]     = "bongocat";
constexpr uint16_t OTA_HTTP_PORT      = 80;
// Shut down OTA WiFi AP after this many ms of uptime (0 = stay on permanently).
// Keeping a finite window saves battery and allows deep sleep afterward.
constexpr uint32_t OTA_AP_TIMEOUT_MS  = 180000;  // 3 minutes

// --- Power / Deep Sleep ---
constexpr bool     IDLE_SLEEP_ENABLED    = true;
constexpr uint32_t IDLE_SLEEP_TIMEOUT_MS = 60000; // sleep after 60 s idle (once OTA AP is off)
