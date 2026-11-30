"""
boot.py — Runs before main.py on every power-on.

Starts a WiFi Access Point + WebREPL so you can upload files
wirelessly without a USB cable.

HOW TO USE:
  1. On first flash, enable WebREPL once via USB:
       import webrepl_setup   (follow prompts, then reset)
  2. After that, on every boot this script starts the AP.
  3. Connect your PC to WiFi: BongoCat / bongocat123
  4. Open: http://micropython.org/webrepl  (or use mpremote / rshell)
  5. Connect to ws://192.168.4.1:8266
  6. Upload files directly — no cable needed!

NOTE: OTA_ENABLED = False in config.py disables this for lower power.
"""

import config

if config.OTA_ENABLED:
    try:
        import network
        import webrepl

        ap = network.WLAN(network.AP_IF)
        ap.active(True)
        ap.config(
            essid=config.OTA_SSID,
            password=config.OTA_PASSWORD,
            authmode=network.AUTH_WPA_WPA2_PSK,
        )

        # Wait until AP is active (usually instant)
        import time
        timeout = 10
        while not ap.active() and timeout > 0:
            time.sleep_ms(100)
            timeout -= 1

        if ap.active():
            print(f"[OTA] WiFi AP: {config.OTA_SSID}  IP: {ap.ifconfig()[0]}")
            webrepl.start(password=config.WEBREPL_PASSWORD)
            print("[OTA] WebREPL started on ws://192.168.4.1:8266")
        else:
            print("[OTA] AP failed to start — continuing without OTA")

    except Exception as e:
        print(f"[OTA] boot error: {e}")
