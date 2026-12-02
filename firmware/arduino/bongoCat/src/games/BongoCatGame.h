#pragma once
#include "Game.h"

class BongoCatGame : public Game {
public:
    const char* id() const override { return "bongo_cat"; }
    const char* label() const override { return "Bongo Cat"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;

private:
    static uint8_t pawCode(const TouchChannel& ch, uint32_t nowMs);
    uint8_t lastLeft_ = 255;
    uint8_t lastRight_ = 255;
};
