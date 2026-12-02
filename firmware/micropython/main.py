"""
main.py — BongoCat entry point for Seeed Studio XIAO ESP32C3

Changes from v1:
  - Hardware I2C (400 KHz) instead of SoftI2C  → 2× faster display
  - TTP223 capacitive touch support (active HIGH, no pull-up)
  - Pre-built FrameBuffers inside game class → zero per-frame allocation
  - Fixed: 'await' was missing in debounce loop (now debounce in game class)
  - Game selector: hold left+top touch at boot for 2 s to pick game
  - Modular game system: each game is a class in games/
"""

from machine import Pin, I2C
import asyncio
import time
import ssd1306
import config
import common
from games.bongo_cat import BongoCat


# ---- Hardware I2C (uses XIAO hardware I2C0, 400 KHz) ----
i2c = I2C(
    config.I2C_ID,
    sda=Pin(config.I2C_DATA_PIN),
    scl=Pin(config.I2C_CLOCK_PIN),
    freq=config.I2C_FREQ,
)

# ---- OLED Display ----
display = ssd1306.SSD1306_I2C(config.DISPLAY_WIDTH, config.DISPLAY_HEIGHT, i2c)
display.rotate(config.DISPLAY_ROTATE)
display.contrast(config.DISPLAY_CONTRAST)

# ---- Touch Inputs (TTP223 — active HIGH) ----
# No pull-up needed; TTP223 uses CMOS push-pull output
touch_l   = Pin(config.TOUCH_L_PIN,   Pin.IN)
touch_r   = Pin(config.TOUCH_R_PIN,   Pin.IN)
touch_top = Pin(config.TOUCH_TOP_PIN, Pin.IN)


# ---- Game selector (hold left + top for GAME_SELECT_HOLD_MS at boot) ----
def _select_game() -> str:
    """Returns game name. Blocking, runs before asyncio starts."""
    print("[BOOT] Hold left + top touch to enter game selector...")
    start = time.ticks_ms()
    while time.ticks_diff(time.ticks_ms(), start) < config.GAME_SELECT_HOLD_MS:
        left_held = bool(touch_l.value()) if config.TOUCH_ACTIVE_HIGH else not bool(touch_l.value())
        top_held  = bool(touch_top.value()) if config.TOUCH_ACTIVE_HIGH else not bool(touch_top.value())
        if not (left_held and top_held):
            return config.DEFAULT_GAME
        time.sleep_ms(50)

    # Both held for full duration → show selector
    games = ['bongo_cat']   # extend as more games are added
    idx = 0

    display.fill(0)
    display.text('SELECT GAME', 20, 10, 1)
    display.text(f'> {games[idx]}', 10, 30, 1)
    display.text('L=prev  R=next', 5, 50, 1)
    display.show()
    time.sleep_ms(500)

    while True:
        l = bool(touch_l.value()) if config.TOUCH_ACTIVE_HIGH else not bool(touch_l.value())
        r = bool(touch_r.value()) if config.TOUCH_ACTIVE_HIGH else not bool(touch_r.value())
        t = bool(touch_top.value()) if config.TOUCH_ACTIVE_HIGH else not bool(touch_top.value())

        if l:
            idx = (idx - 1) % len(games)
            time.sleep_ms(300)
        if r:
            idx = (idx + 1) % len(games)
            time.sleep_ms(300)
        if t:
            break  # confirm selection

        display.fill(0)
        display.text('SELECT GAME', 20, 10, 1)
        display.text(f'> {games[idx]}', 10, 30, 1)
        display.text('TOP=confirm', 20, 50, 1)
        display.show()
        time.sleep_ms(50)

    return games[idx]


# ---- Main ----
async def run():
    game_name = _select_game()
    print(f"[BOOT] Starting game: {game_name}")
    await common.blink(3)   # 3 quick blinks = ready

    if game_name == 'bongo_cat':
        game = BongoCat(display, touch_l, touch_r)
        await game.run()
    # Future games:
    # elif game_name == 'dino_run':
    #     from games.dino_run import DinoRun
    #     await DinoRun(display, touch_l, touch_r).run()


loop = asyncio.get_event_loop()
loop.set_exception_handler(common.exception_handler)
loop.create_task(run())
loop.run_forever()
