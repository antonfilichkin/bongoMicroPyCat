from machine import Pin
from time import sleep_ms
import asyncio
import config


# ---- Asyncio event loop exception handler ----
def exception_handler(loop, context):
    task = f"'{context['task']}' " if 'task' in context else ''
    print(f"[ERR] Task {task}failed: msg={context['message']}, ex={context['exception']}")


# ---- Status LED (GPIO10 on XIAO ESP32C3) ----
# XIAO LED is active LOW (on when pin is LOW)
_led = Pin(config.LED_PIN, Pin.OUT)
_led.value(1)  # off at start


def led_on():
    _led.value(0)


def led_off():
    _led.value(1)


def sleep_with_blink(seconds: int, blink_interval_ms: int = 100):
    """Blocking blink for startup indication."""
    millis = seconds * 1000
    while millis > 0:
        _led.value(not _led.value())
        sleep_ms(blink_interval_ms)
        millis -= blink_interval_ms
    _led.value(1)


async def blink(times: int, blink_interval_ms: int = 20):
    """Non-blocking blink for async contexts."""
    for _ in range(times):
        _led.value(0)
        await asyncio.sleep_ms(blink_interval_ms)
        _led.value(1)
        await asyncio.sleep_ms(blink_interval_ms)
