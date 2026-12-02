#!/usr/bin/env bash
# tools/flash.sh — Flash MicroPython firmware + BongoCat files to XIAO ESP32C3
#
# Usage:
#   ./tools/flash.sh              # auto-detect port, flash everything
#   ./tools/flash.sh /dev/ttyACM0 # specify port manually
#   ./tools/flash.sh --firmware-only
#   ./tools/flash.sh --code-only
#
# Requirements:
#   pip install esptool mpremote

set -e

PORT="${1:-auto}"
FIRMWARE_DIR="$(dirname "$0")/../firmware/micropython"
MICROPYTHON_BIN="${MICROPYTHON_BIN:-micropython-esp32c3.bin}"  # download from micropython.org/download/ESP32_GENERIC_C3/

# ---- Auto-detect port ----
if [ "$PORT" = "auto" ]; then
    if [[ "$OSTYPE" == "darwin"* ]]; then
        PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)
    else
        PORT=$(ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null | head -1)
    fi
    [ -z "$PORT" ] && { echo "[ERR] No serial port found. Connect USB-C cable."; exit 1; }
    echo "[INFO] Detected port: $PORT"
fi

# ---- Flash MicroPython firmware ----
if [ "$1" != "--code-only" ]; then
    echo "[STEP 1] Erasing flash..."
    esptool.py --chip esp32c3 --port "$PORT" erase_flash

    echo "[STEP 2] Flashing MicroPython..."
    esptool.py --chip esp32c3 --port "$PORT" --baud 921600 write_flash -z 0x0 "$MICROPYTHON_BIN"
    echo "[OK] Firmware flashed."
    sleep 2
fi

# ---- Upload project files ----
if [ "$1" != "--firmware-only" ]; then
    echo "[STEP 3] Uploading project files via mpremote..."
    cd "$FIRMWARE_DIR"
    mpremote connect "$PORT" fs mkdir games 2>/dev/null || true
    mpremote connect "$PORT" fs mkdir lib   2>/dev/null || true
    mpremote connect "$PORT" cp boot.py   :boot.py
    mpremote connect "$PORT" cp main.py   :main.py
    mpremote connect "$PORT" cp config.py :config.py
    mpremote connect "$PORT" cp common.py :common.py
    mpremote connect "$PORT" cp images.py :images.py
    mpremote connect "$PORT" cp games/__init__.py :games/__init__.py
    mpremote connect "$PORT" cp games/bongo_cat.py :games/bongo_cat.py
    mpremote connect "$PORT" cp lib/ssd1306.py :lib/ssd1306.py 2>/dev/null || true
    echo "[OK] Files uploaded."

    echo "[STEP 4] Enabling WebREPL (one-time)..."
    mpremote connect "$PORT" exec "import webrepl_setup" 2>/dev/null || true

    echo "[DONE] Reset your device!"
fi
