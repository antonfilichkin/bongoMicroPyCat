# ============================================================
# BongoCat Config — Seeed Studio XIAO ESP32C3
# ============================================================

# --- Hardware I2C ---
I2C_ID         = 0
I2C_DATA_PIN   = 6     # D4 / SDA
I2C_CLOCK_PIN  = 7     # D5 / SCL
I2C_FREQ       = 400_000  # 400 KHz Fast-mode

# --- Display ---
DISPLAY_WIDTH    = 128
DISPLAY_HEIGHT   = 64
DISPLAY_CONTRAST = 255
DISPLAY_ROTATE   = False

# --- Touch Inputs (TTP223 — Active HIGH, no pull-up needed) ---
# Default momentary mode (pad B open). Power from 3V3 only!
# TTP223 output is already hardware-debounced.
TOUCH_L_PIN   = 2   # D0 — left side touch pad
TOUCH_R_PIN   = 3   # D1 — right side touch pad
TOUCH_TOP_PIN = 4   # D2 — top touch pad (optional / future)

# Set True for TTP223 (active HIGH), False for mechanical buttons (PULL_UP, active LOW)
TOUCH_ACTIVE_HIGH = True

# Debounce for mechanical buttons only (TTP223 is already debounced by IC)
BUTTON_DEBOUNCE_DELAY_MS = 20

# Tap timeout — below this ms = single tap, above = held
TAP_TIMEOUT_MS = 400

# --- Status LED ---
LED_PIN = 10    # GPIO10 / D10 on XIAO ESP32C3

# --- OTA / Remote Upload via WebREPL ---
OTA_ENABLED       = True
OTA_SSID          = 'BongoCat'       # WiFi AP name
OTA_PASSWORD      = 'bongocat123'    # WiFi AP password (min 8 chars)
WEBREPL_PASSWORD  = 'bongo123'       # WebREPL connection password

# --- Game Settings ---
DEFAULT_GAME = 'bongo_cat'  # 'bongo_cat' | future: 'dino_run', 'pong', etc.
# Hold both left+top touch at boot to enter game selector
GAME_SELECT_HOLD_MS = 2000
