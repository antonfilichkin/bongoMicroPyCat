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
// GPIOs 2, 3, 4 are all LP/RTC-capable for ESP32-C3 deep-sleep wakeup.
constexpr int      TOUCH_L_PIN      = 2;         // D0 — left side touch pad
constexpr int      TOUCH_R_PIN      = 3;         // D1 — right side touch pad
constexpr int      TOUCH_TOP_PIN    = 4;         // D2 — top touch pad

// Set true for TTP223 (active HIGH), false for mechanical switches (INPUT_PULLUP, active LOW)
constexpr bool     TOUCH_ACTIVE_HIGH        = true;
constexpr uint32_t BUTTON_DEBOUNCE_DELAY_MS = 20;   // used only when TOUCH_ACTIVE_HIGH == false
constexpr uint32_t TAP_TIMEOUT_MS           = 400;  // <= 400 ms = tap, > 400 ms = hold
constexpr uint32_t GAME_SELECT_HOLD_MS      = 2000; // hold L + Top to open game selector

// --- Status LED ---
constexpr int      LED_PIN          = 10;        // D10 / GPIO10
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
