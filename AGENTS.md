# AGENTS.md

Guide for coding agents working in this repository. Humans: start with `README.md`.

## What this is

BongoCat: a small handheld toy on a **Seeed Studio XIAO ESP32C3** with a 0.96" SSD1306 OLED (I²C),
four TTP223 capacitive touch pads, a protected 503040 LiPo and a 3D-printed enclosure. It boots into
Bongo Cat and has a few mini games, a game menu, an info screen (battery and system), WiFi OTA updates
and deep sleep.

## Layout

| Path | What |
|------|------|
| `firmware/arduino/` | **Main firmware** (C++/Arduino, PlatformIO). Work here unless told otherwise. |
| `firmware/arduino/platformio.ini` | Envs `seeed_xiao_esp32c3` (USB) and `seeed_xiao_esp32c3_ota` (espota to 192.168.4.1). `src_dir = bongoCat`. |
| `firmware/arduino/bongoCat/bongoCat.ino` | Setup, main loop, screen state machine (Game / Menu / Info), info pages, idle sleep. |
| `firmware/arduino/bongoCat/src/config.h` | **Single source of truth** for pins, timings, OTA and battery settings. |
| `firmware/arduino/bongoCat/src/hal/` | `TouchInput.h`, `BatteryMonitor.h`, `OtaManager.{h,cpp}` (WiFi AP, web server, OTA), `DashboardPage.h` (the web dashboard, one PROGMEM page), `PowerManager.h`. |
| `firmware/arduino/bongoCat/src/games/` | `Game.h` interface plus one class per game. |
| `firmware/arduino/bongoCat/src/assets/bitmaps.h` | PROGMEM 128×64 Bongo Cat frames (generated). |
| `firmware/micropython/` | Legacy MicroPython firmware. Still uses the old 3-pad wiring; not maintained alongside the C++ code. |
| `docs/wiring.html` | Wiring sheet (diagram, connection list, checklist). Source of `docs/wiring.svg`. |
| `enclosure/` | Enclosure versions: `v1`, `v2_xiao` (OpenSCAD, 3 pads), `v3_xiao` (current: SolidCraft `.sc` + STEP + per-part STLs shell / clamp / holder / cover). |
| `images/` | Source PNG frames for the bitmaps. |
| `tools/` | `png_to_bitmap.py`, `wiring_svg.py`, `flash_c.{ps1,sh}` (PlatformIO), `flash.sh` (MicroPython). |

`PLAN.md`, `out/` and `.idea/` are local and untracked: don't commit them. `.pio/` is build output and is gitignored.

## Build, flash, monitor

PlatformIO Core is the toolchain (`pio`; on the maintainer's Windows machine it lives in `~/.platformio/penv`).

```bash
pio run -d firmware/arduino -e seeed_xiao_esp32c3                       # build
pio run -d firmware/arduino -e seeed_xiao_esp32c3 -t upload             # flash over USB (add --upload-port COMx)
pio run -d firmware/arduino -e seeed_xiao_esp32c3_ota -t upload         # flash over WiFi (join the BongoCat AP first)
pio device monitor -d firmware/arduino                                  # serial at 115200
```

`tools/flash_c.ps1` / `tools/flash_c.sh` wrap the upload (`-Ota` / `--ota` for WiFi).

- The first build downloads the ESP32 platform and compiles the core: about 15 minutes. Later builds take seconds.
- **There are no unit tests.** "Done" means it builds with **zero warnings in project code**, and hardware behaviour is checked on a real board when one is connected.
- Watch the flash budget: the app partition is 1.25 MB and the build is at about 87%. Report the `Flash:` line after changes that add code or assets.
- Serial logs print only at boot and on events (`[OTA]`, `[GAME]`, `[PWR]`). USB CDC re-enumerates on reset, so open the port right after reset to catch the boot lines.
- After `OTA_AP_TIMEOUT_MS` (3 min) plus `IDLE_SLEEP_TIMEOUT_MS` (60 s) idle, the board deep-sleeps and **disappears from USB**. Wake it with RESET or by touching Menu and Info together before flashing.

## Hardware rules (do not break)

Pin map (XIAO label / GPIO), mirrored in `config.h`, `README.md` and `docs/wiring.html`:

| Function | Pin |
|----------|-----|
| Menu pad (top edge, wakes) | D1 / GPIO3 |
| Info pad (top edge, wakes) | D3 / GPIO5 |
| Left pad (under display) | D7 / GPIO20 |
| Right pad (under display) | D10 / GPIO10 |
| Battery sense, 220k/220k divider from BAT+ | D2 / A2 / GPIO4 |
| OLED SDA / SCL (swapped vs. the XIAO silkscreen, as soldered) | D5 / GPIO7, D4 / GPIO6 |
| Unused, must stay free | D0 / GPIO2, D8 / GPIO8, D9 / GPIO9 (strapping); D6 / GPIO21 (UART0 TX, drives at boot) |

- **Strapping pins:** GPIO2 and GPIO9 must be HIGH at reset. An idle TTP223 holds its line LOW, so never put a pad on D0 or D9, and avoid D8.
- **Deep-sleep wake:** only GPIO0–5 can wake the ESP32-C3, which is why only the top-edge Menu/Info pads wake the board. `PowerManager.h` has a `static_assert` that enforces it. C3 GPIO wake is OR-only, so the "both pads" wake is done in software: `PowerManager::confirmWakeOrSleep()` runs first in `setup()` and sleeps again unless both pads are held (`WAKE_NEEDS_BOTH_PADS`, `WAKE_CONFIRM_MS`). Keep it before any display or WiFi init.
- **ADC:** battery sense must use ADC1 (GPIO0–4). GPIO5 is ADC2, which ESP-IDF does not support on the C3.
- Touch inputs are active-HIGH push-pull (TTP223 jumpers A/B open) with internal pull-downs, so missing modules read as "not pressed".
- Everything runs from 3V3, never 5V.

If you change a pin, update **all three**: `config.h`, `README.md` (hardware table, wiring block, controls), and `docs/wiring.html`, then regenerate the SVG (below).

## Toolchain gotchas

- PlatformIO currently resolves **arduino-esp32 4.x on ESP-IDF 6.x**. Several IDF APIs were renamed. Example: deep-sleep GPIO wake is `esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown` on IDF ≥ 6 and `esp_deep_sleep_enable_gpio_wakeup` before that. Gate on `ESP_IDF_VERSION` instead of picking one, as `PowerManager.h` does.
- The `.ino` is preprocessed: functions live in an anonymous namespace, and `setup()`/`loop()` are forward-declared at the top so the generated prototypes don't land inside it. Keep that pattern.
- USB is the C3's hardware CDC (`ARDUINO_USB_MODE=1`, `ARDUINO_USB_CDC_ON_BOOT=1`), so `Serial` is `HWCDC`.
- `RTC_DATA_ATTR` variables survive deep sleep (used to resume the last game).

## Firmware conventions

- C++17, 4-space indent, `constexpr` constants in `config.h` (UPPER_SNAKE), classes in PascalCase, members with a trailing `_`, globals in the `.ino` prefixed `g`.
- Keep the main loop non-blocking: frame pacing is `TARGET_FRAME_MS` (20 ms), and `OtaManager::handle()` must keep running. No `while` loops waiting on input.
- Web dashboard: `OtaManager` serves `DashboardPage.h` and a JSON API; the sketch plugs in through `DashboardApi` hooks (`buildStatusJson`, the OLED buffer, game select, reboot). The page must stay self-contained (the AP has no internet). Add a status field in `buildStatusJson()` and read it in the page's `status()`.
- Only redraw the OLED when something changed or on a timer. A full-frame I²C push takes about 25 ms at 400 kHz.
- Input: games receive `TouchState` and read only `left`/`right`. `menu`/`info` belong to the main loop's screen state machine, and `anyJustPressed()` deliberately covers only the game pads. The main loop honours `menu`/`info` in a game only while `Game::topPadsEnabled()` is true: games with a game-over screen return `gameOver_`, Bongo Cat keeps the default `true`.

### Adding a game

1. Add `src/games/MyGame.{h,cpp}` implementing `Game` (`id()`, `label()`, `begin()`, `update()`).
2. Include it in `bongoCat.ino`, create an instance and add it to `kGames[]`. The menu shows 5 rows and scrolls past that.
3. Use only the Left/Right pads; touching both at once is the only extra gesture.
4. If the game can end, give it a game-over screen and override `topPadsEnabled()` to return true only there.
5. Build, check the flash usage, and document the controls in `README.md`.

## Docs and assets

- Wiring diagram: edit the `<svg>` in `docs/wiring.html`, then regenerate the README image:
  `python tools/wiring_svg.py docs/wiring.html docs/wiring.svg`. Check both light and dark (the SVG follows `prefers-color-scheme`).
- Bitmaps: `python tools/png_to_bitmap.py images/x.png --key p00 --format c` prints a `BITMAP_P00` PROGMEM array. Paste it into `src/assets/bitmaps.h`. **Don't overwrite that file**: it also holds `BITMAP_WIDTH/HEIGHT/BYTES` and the `getPawBitmap()` lookup, which the tool doesn't generate. Use `--format py` for MicroPython.
- Enclosure v3: `enclosure/v3_xiao/bongoCat_v3.sc` is a SolidCraft model; change it through its parameters (`solidcraft-cli script` dumps the history, `run` applies a patch), never while the SolidCraft GUI has it open, and re-export the STLs laid on their print faces.
- Enclosure v2: `enclosure/v2_xiao/bongoCat_xiao.scad` exports a part by calling `render_shell()` / `render_lid()` from a wrapper file with `openscad -o part.stl`. Check exported STLs for disconnected bodies before calling them printable.

## Git

- Branch off `main`; PRs go to `main`. Commit messages use conventional prefixes (`feat:`, `fix(scope):`, `docs:`, `chore:`).
- Stage explicit paths. The maintainer often has unrelated local work (enclosure exports, IDE files) in the tree.
- Never commit build output, `PLAN.md`, `out/` or `.idea/`.
