#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "../hal/TouchInput.h"

class Game {
public:
    virtual ~Game() = default;
    virtual const char* id() const = 0;
    virtual const char* label() const = 0;
    virtual void begin(Adafruit_SSD1306& display) = 0;
    virtual void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) = 0;
    // Whether the Menu/Info pads may open the menu or info screen right now. Games with a
    // game-over screen allow it only there, so a stray touch can't end a run; games without
    // one (Bongo Cat) keep the default, or there'd be no way out.
    virtual bool topPadsEnabled() const { return true; }
};
