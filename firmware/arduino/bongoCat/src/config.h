#pragma once
#include <Arduino.h>

// ============================================================
// BongoCat Config — Seeed Studio XIAO ESP32C3
// ============================================================

// --- Hardware I2C ---
// The OLED is wired with SDA and SCL the other way round from the XIAO's silkscreen
// (any GPIO can carry I2C on the C3), so SDA is on D5 and SCL on D4.
constexpr int      I2C_SDA_PIN      = 7;         // D5 / GPIO7
constexpr int      I2C_SCL_PIN      = 6;         // D4 / GPIO6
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
// Only GPIO0-5 can wake the ESP32-C3 from deep sleep, so the two top-edge
// pads (Menu/Info) get those; the game pads under the display cannot wake it.
constexpr int      TOUCH_L_PIN      = 20;        // D7 — under display, left
constexpr int      TOUCH_R_PIN      = 10;        // D10 — under display, right
constexpr int      TOUCH_MENU_PIN   = 3;         // D1 — top edge, left:  game menu   (wakes)
constexpr int      TOUCH_INFO_PIN   = 5;         // D3 — top edge, right: info screen (wakes)

// Set true for TTP223 (active HIGH), false for mechanical switches (INPUT_PULLUP, active LOW)
constexpr bool     TOUCH_ACTIVE_HIGH        = true;
constexpr uint32_t BUTTON_DEBOUNCE_DELAY_MS = 20;   // used only when TOUCH_ACTIVE_HIGH == false
constexpr uint32_t TAP_TIMEOUT_MS           = 400;  // <= 400 ms = tap, > 400 ms = hold
// While a game ignores the top pads (mid-run), this many quick Menu taps still open the menu.
constexpr uint8_t  MENU_ESCAPE_TAPS         = 5;
constexpr uint32_t MENU_ESCAPE_GAP_MS       = 600;  // max time between taps in the sequence

// --- Battery sense ---
// 2 x 220k divider (matched pair) from BAT+ to GND, midpoint to D2/A2 (ADC1, not a strapping pin).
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
// The C3 wakes on either top pad (its GPIO wake is OR-only). With this on, setup() then
// checks that Menu AND Info are both held within WAKE_CONFIRM_MS, else it sleeps again
// at once, before the display or WiFi start. Power-on and RESET always boot.
constexpr bool     WAKE_NEEDS_BOTH_PADS  = true;
constexpr uint32_t WAKE_CONFIRM_MS       = 800;   // time to get the second pad down
constexpr uint32_t WAKE_RELEASE_WAIT_MS  = 3000;  // wait this long for release before re-sleeping
