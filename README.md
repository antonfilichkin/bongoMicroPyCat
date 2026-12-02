w# BongoCat 🐱

> C/C++ (Arduino) & MicroPython project for **Seeed Studio XIAO ESP32C3** with 0.96" OLED display and TTP223 capacitive touch sensors.

---

## Hardware

| Part | Model | Notes |
|------|-------|-------|
| MCU | [Seeed XIAO ESP32C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html) | Built-in LiPo charger, USB-C, WiFi/BT |
| Display | 0.96" SSD1306 OLED 128×64 I2C | 4-pin, powered from 3V3 |
| Touch L | TTP223 capacitive touch module | Left side of enclosure |
| Touch R | TTP223 capacitive touch module | Right side of enclosure |
| Touch Top | TTP223 capacitive touch module | Top of enclosure |
| Battery | LiPo 502030 ~200 mAh | Directly to XIAO BAT+ / GND pads |

### Wiring

![BongoCat wiring diagram](docs/wiring.svg)

Full wiring sheet with connection list and pre-power checklist: [`docs/wiring.html`](docs/wiring.html) (open locally in a browser).

```
XIAO ESP32C3        OLED (SSD1306)
─────────────       ──────────────
D4 / GPIO6 ──SDA──► SDA
D5 / GPIO7 ──SCL──► SCL
3V3        ─────── VCC
GND        ─────── GND

XIAO ESP32C3        TTP223 (×3, all identical wiring)
─────────────       ──────────────────────────────
3V3        ─────── VCC   ⚠️ Use 3V3 NOT 5V!
GND        ─────── GND
D0 / GPIO2 ──IO──  Touch LEFT
D1 / GPIO3 ──IO──  Touch RIGHT
D2 / GPIO4 ──IO──  Touch TOP
```

> **TTP223 note:** Leave solder pads A and B **open** (default). This gives Active-HIGH momentary output — no code-side pull-up needed.

---

## Project Structure

```
bongoMicroPyCat/
├── firmware/
│   ├── arduino/                  ← C/C++ firmware (recommended: PROGMEM bitmaps, 5 games, OTA, deep sleep)
│   │   ├── platformio.ini        ← PlatformIO config (USB & OTA environments)
│   │   └── bongoCat/
│   │       ├── bongoCat.ino      ← Main loop, game selector, idle sleep
│   │       └── src/
│   │           ├── config.h      ← Pin assignments, OTA & sleep settings
│   │           ├── assets/bitmaps.h
│   │           ├── hal/          ← TouchInput, OtaManager, PowerManager
│   │           └── games/        ← BongoCat, DinoRun, Pong, FlappyBird, Snake
│   └── micropython/              ← Legacy MicroPython firmware
│       ├── boot.py
│       ├── main.py
│       ├── config.py
│       ├── common.py
│       ├── images.py
│       ├── lib/
│       └── games/
│           ├── __init__.py
│           └── bongo_cat.py
│
├── enclosure/
│   ├── v1/                  ← Original ESP32-C3 Mini enclosure
│   └── v2_xiao/
│       └── bongoCat_xiao.scad  ← OpenSCAD — XIAO ESP32C3 enclosure
│
├── images/                  ← Source PNG frames
├── tools/
│   ├── png_to_bitmap.py     ← Convert PNG → MicroPython bytearray or C PROGMEM array
│   ├── flash_c.ps1          ← PlatformIO build/upload (Windows)
│   ├── flash_c.sh           ← PlatformIO build/upload (Linux/macOS)
│   └── flash.sh             ← MicroPython flash via esptool + mpremote
└── README.md
```

---

## C / Arduino Firmware (Recommended)

### Build & Flash via PlatformIO

```bash
# USB upload
./tools/flash_c.sh              # Linux/macOS
.\tools\flash_c.ps1             # Windows

# Wireless OTA upload (connect to WiFi: BongoCat / bongocat123)
./tools/flash_c.sh --ota
.\tools\flash_c.ps1 -Ota
```

Or open `firmware/arduino/bongoCat/bongoCat.ino` in Arduino IDE with the **Seeed XIAO ESP32C3** board selected and `Adafruit SSD1306` + `Adafruit GFX Library` installed.

### Wireless Browser OTA (C Firmware)

1. Power on the device (OTA AP stays active for `OTA_AP_TIMEOUT_MS`, default 3 minutes)
2. Connect to WiFi `BongoCat` / `bongocat123`
3. Open `http://192.168.4.1/` and upload the compiled `.bin`

### Included Games & Controls

Hold **Left + Top** for 2 seconds (at boot or anytime in-game) to open the game selector (`L` = prev, `R` = next, `Top` = confirm):

- **Bongo Cat** — `L`/`R` paws, `Top` taps both paws
- **Dino Run** — `L`/`Top` jump, `R` duck
- **Pong** — `L` up, `R` down, `Top` reset
- **Flappy Bird** — `L`/`R`/`Top` flap
- **Snake** — `L` turn left, `R` turn right

After OTA AP timeout and `IDLE_SLEEP_TIMEOUT_MS` (default 60 s) of inactivity, the device enters ESP32-C3 deep sleep and wakes on any touch pad.

---

## First Flash (USB)

```bash
# 1. Install tools
pip install esptool mpremote

# 2. Download MicroPython for ESP32-C3
# https://micropython.org/download/ESP32_GENERIC_C3/
# Save as: micropython-esp32c3.bin

# 3. Flash everything
./tools/flash.sh       # auto-detects USB port
```

---

## Remote Code Upload (Wireless / OTA)

After the first flash, you never need a USB cable again:

1. **Power on** the device  
2. **Connect** your PC to WiFi: `BongoCat` / password: `bongocat123`  
3. **Open** [micropython.org/webrepl](https://micropython.org/webrepl)  
4. **Connect** to `ws://192.168.4.1:8266` with password `bongo123`  
5. Upload any file via the web interface

Or use `mpremote` on the network:
```bash
mpremote connect ws:192.168.4.1 cp firmware/micropython/main.py :main.py
```

---

## Game Selector

Hold **Left + Top** touch pads for 2 seconds at boot to enter the game selector.  
Navigate with Left/Right, confirm with Top.

---

## Adding New Games

1. Create `firmware/micropython/games/my_game.py`
2. Implement class with `__init__(display, touch_l, touch_r)` and `async run()`
3. Register in `games/__init__.py` → `AVAILABLE_GAMES`
4. Add `elif game_name == 'my_game':` in `main.py`

---

## Enclosure (v2)

Parametric OpenSCAD design — open `enclosure/v2_xiao/bongoCat_xiao.scad` in OpenSCAD.

Uncomment one render at a time, then export STL:
- `render_shell()` → print first
- `render_lid()` → print second

Print settings: 0.2 mm layers, 3 walls, 20% infill, PLA/PETG, no supports.
