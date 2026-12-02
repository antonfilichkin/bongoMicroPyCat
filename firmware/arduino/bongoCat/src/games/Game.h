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
};
