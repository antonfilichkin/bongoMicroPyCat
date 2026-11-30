"""
games/bongo_cat.py — Bongo Cat game logic

Reads left/right/top TTP223 touch sensors and renders
the matching frame from the paws bitmap dictionary.

Paw state codes:
  '0' = paw resting (not being tracked)
  '1' = paw tapped briefly
  '2' = paw held (> TAP_TIMEOUT_MS)

Frame key format: f"p{left_code}{right_code}"
  e.g. 'p00' = both resting, 'p12' = left tapped + right held
"""

import asyncio
import framebuf
import time
import config
import images


class BongoCat:
    def __init__(self, display, touch_l, touch_r):
        self.display = display
        self.touch_l = touch_l
        self.touch_r = touch_r

        # Pre-build ALL FrameBuffer objects at startup — zero per-frame allocation
        self.frames = {
            key: framebuf.FrameBuffer(data, 128, 64, framebuf.MONO_HLSB)
            for key, data in images.paws.items()
        }

        self._last_tap = {}   # tracks tap start time per paw name

    def _read_touch(self, pin) -> bool:
        """Returns True if touch is active, normalised for active-high or active-low."""
        raw = pin.value()
        return bool(raw) if config.TOUCH_ACTIVE_HIGH else not bool(raw)

    def _paw_code(self, paw: str, touched: bool) -> str:
        """
        Returns '0' (resting), '1' (brief tap), or '2' (held/long press).
        Uses wall-clock ms so the event loop is never blocked.
        """
        now = time.ticks_ms()
        if touched:
            if paw not in self._last_tap:
                self._last_tap[paw] = now
                return '1'
            elif time.ticks_diff(now, self._last_tap[paw]) > config.TAP_TIMEOUT_MS:
                return '2'   # held
            else:
                return '1'   # still a fresh tap
        else:
            self._last_tap.pop(paw, None)
            return '0'

    def _frame_key(self) -> str:
        left  = self._paw_code('left',  self._read_touch(self.touch_l))
        right = self._paw_code('right', self._read_touch(self.touch_r))
        key = f"p{left}{right}"
        # Fallback to p00 if a generated key isn't in the bitmap set
        return key if key in self.frames else 'p00'

    async def run(self):
        """Main game loop — call with asyncio."""
        display = self.display
        while True:
            key = self._frame_key()
            display.fill(0)
            display.blit(self.frames[key], 0, 0)
            display.show()
            await asyncio.sleep_ms(20)   # ~50 FPS ceiling, display limits to ~25 FPS
