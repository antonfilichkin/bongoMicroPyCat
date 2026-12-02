#!/usr/bin/env bash
# tools/flash_c.sh — Build and flash C/Arduino firmware to Seeed XIAO ESP32C3
#
# Usage:
#   ./tools/flash_c.sh        # USB upload via PlatformIO
#   ./tools/flash_c.sh --ota  # Wireless OTA upload (connect to BongoCat WiFi first)

set -e

ARDUINO_DIR="$(dirname "$0")/../firmware/arduino"

if [ "${1:-}" = "--ota" ]; then
    pio run -d "$ARDUINO_DIR" -e seeed_xiao_esp32c3_ota -t upload
else
    pio run -d "$ARDUINO_DIR" -e seeed_xiao_esp32c3 -t upload
fi
