w# BongoCat 🐱

> C/C++ (Arduino) & MicroPython project for **Seeed Studio XIAO ESP32C3** with 0.96" OLED display and TTP223 capacitive touch sensors.

----

## Hardware

| Part | Model | Notes |
|------|-------|-------|
| MCU | [Seeed XIAO ESP32C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html) | Built-in LiPo charger, USB-C, WiFi/BT |
| Display | 0.96" SSD1306 OLED 128×64 I2C | 4-pin, powered from 3V3 |
| Touch Left / Right | 2× TTP223 capacitive touch module | Under the display: game controls |
| Touch Menu / Info | 2× TTP223 capacitive touch module | Top edge: game menu, info screen; both together wake from sleep |
| Battery | LiPo 503040 (5 × 30 × 40 mm, ~600 mAh), with protection PCB | Directly to XIAO BAT+ / BAT− pads |
| Battery sense | 2× 220 kΩ resistors (matched pair) | Divider BAT+ → D2 → GND for the battery readout |

### Wiring

![BongoCat wiring diagram](docs/wiring.svg)

Full wiring sheet with connection list and pre-power checklist: [`docs/wiring.html`](docs/wiring.html) (open locally in a browser).

```
XIAO ESP32C3        OLED (SSD1306)
─────────────       ──────────────
D4 / GPIO6 ──SCL──► SCL   (swapped vs. the XIAO silkscreen,
D5 / GPIO7 ──SDA──► SDA    set in config.h)
3V3        ─────── VCC
GND        ─────── GND

XIAO ESP32C3         TTP223 (×4, all identical wiring)
─────────────        ──────────────────────────────
3V3         ─────── VCC   ⚠️ Use 3V3 NOT 5V!
GND         ─────── GND
D1 / GPIO3  ──IO──  Touch MENU   (top edge, wakes)
D3 / GPIO5  ──IO──  Touch INFO   (top edge, wakes)
D7 / GPIO20 ──IO──  Touch LEFT   (under display)
D10/ GPIO10 ──IO──  Touch RIGHT  (under display)

XIAO ESP32C3         Battery sense
─────────────        ──────────────────────────────
BAT+ pad ── 220k ──┬── D2 / A2 / GPIO4
                   └── 220k ── GND
```

> **TTP223 note:** Leave solder pads A and B **open** (default). This gives Active-HIGH momentary output — no code-side pull-up needed.

> ⚠️ **Leave D0, D8 and D9 unconnected.** They are boot strapping pins (GPIO2/8/9); an idle TTP223 holds its line LOW, which on D0 or D9 stops the board from booting normally.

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
│   ├── v2_xiao/
│   │   └── bongoCat_xiao.scad  ← OpenSCAD — XIAO ESP32C3 enclosure, 3 pads
│   └── v3_xiao/             ← SolidCraft model + STEP/STL, 4 pads, 503040 LiPo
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

### Web dashboard and browser OTA (C Firmware)

1. Power on or wake the device (the WiFi AP stays up for `OTA_AP_TIMEOUT_MS`, default 3 minutes; **Reboot** in the menu restarts that window)
2. Connect a phone or laptop to WiFi `BongoCat` / `bongocat123`
3. Open `http://192.168.4.1/`

The dashboard is served by the board itself (no internet needed) and updates live:

- **Screen**: a mirror of the OLED
- **Battery**: %, voltage, USB or battery power
- **Games**: tap one to switch the device to it
- **System**: current screen, uptime, free heap, chip temperature, firmware build date
- **Device**: **Keep WiFi on** restarts the 3-minute window; **Reboot**; **Firmware update** uploads a `.bin` with a progress bar, then reboots

The page talks to a small JSON API, handy for scripts: `GET /api/status`, `GET /api/screen` (the 1024-byte SSD1306 buffer), `POST /api/game?i=N`, `POST /api/wifi/extend`, `POST /api/reboot`, `POST /update` (multipart field `firmware`). For example `curl -F firmware=@firmware/arduino/.pio/build/seeed_xiao_esp32c3/firmware.bin http://192.168.4.1/update`.

### Included Games & Controls

| Pad | In a game | In the game menu | On the info screen |
|-----|-----------|------------------|--------------------|
| **Menu** (top left) | open game menu ¹ | start selected game (or reboot) | open game menu |
| **Info** (top right) | open info screen ¹ | cancel, back to game | back to game |
| **Left** / **Right** (under display) | game controls | Right = up, Left = down | previous / next page |

¹ Only on the game-over screen, so a stray touch can't end a run. Mid-run, **5 quick taps on Menu** still open the menu. Bongo Cat has no game over, so there they always work.

Info pages: **Battery** (voltage, %, USB, time to sleep) and **System** (game, WiFi/OTA window, uptime, free heap, chip temperature, firmware date). Leaving the menu or info screen restarts the current game. The last menu row, **Reboot**, restarts the board and returns to the current game; it also turns the `BongoCat` WiFi back on for another `OTA_AP_TIMEOUT_MS`, handy for an OTA update.

- **Bongo Cat** — `L`/`R` paws, both together for both paws
- **Dino Run** — `R` jump, `L` duck
- **Pong** — `R` up, `L` down; first to 7 wins
- **Flappy Bird** — `L` or `R` flap
- **Snake** — `L` turn left, `R` turn right

After OTA AP timeout and `IDLE_SLEEP_TIMEOUT_MS` (default 60 s) of inactivity, the device enters ESP32-C3 deep sleep. Touch **Menu and Info together** (within about a second) to wake it; it resumes the last game. Either pad alone wakes the chip for a moment, but it sees only one pad held and goes straight back to sleep with the screen and WiFi still off (`WAKE_NEEDS_BOTH_PADS` in `config.h` turns this off). Left/Right sit on pins that cannot wake the chip. RESET always boots.

The battery readout needs the 2× 220 kΩ divider (any equal pair works: only the 2:1 ratio matters); if the display is off from a multimeter, set `BATTERY_CALIBRATION` in `config.h` to *multimeter ÷ displayed*.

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

## Game Selector (legacy MicroPython firmware)

The MicroPython firmware still uses the original 3-pad wiring. Hold **Left + Top** touch pads for 2 seconds at boot to enter the game selector.  
Navigate with Left/Right, confirm with Top.

---

## Adding New Games

1. Create `firmware/micropython/games/my_game.py`
2. Implement class with `__init__(display, touch_l, touch_r)` and `async run()`
3. Register in `games/__init__.py` → `AVAILABLE_GAMES`
4. Add `elif game_name == 'my_game':` in `main.py`

---

## Enclosure (v3)

Parametric SolidCraft design for the 4-pad layout and the 503040 LiPo: `enclosure/v3_xiao/bongoCat_v3.sc`, with a `.step` export and one STL per part, already laid on its print face:

| Part | File | Notes |
|------|------|-------|
| Shell | `bongoCat_v3_shell.stl` | Display window 27.0 × 19.6 mm; the OLED lies on the floor on four Ø1.8 mm pins (23.6 × 24.0 mm square), flex-cable pockets on both long edges so it fits either way round |
| Clamp | `bongoCat_v3_clamp.stl` | Flat plate that presses the OLED down onto the pins |
| Holder | `bongoCat_v3_holder.stl` | Flat-printed plate that slides into the side-wall slots and holds the Menu / Info pads |
| Cover | `bongoCat_v3_cover.stl` | Back cover |

Print settings: 0.2 mm layers, 3 walls, 20% infill, PLA/PETG, no supports.

## Enclosure (v2)

Parametric OpenSCAD design for the older 3-pad layout and a 502030 LiPo — open `enclosure/v2_xiao/bongoCat_xiao.scad` in OpenSCAD.

Uncomment one render at a time, then export STL:
- `render_shell()` → print first
- `render_lid()` → print second

Print settings: 0.2 mm layers, 3 walls, 20% infill, PLA/PETG, no supports.
