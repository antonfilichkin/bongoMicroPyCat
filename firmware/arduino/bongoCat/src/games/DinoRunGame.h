#pragma once
#include "Game.h"

class DinoRunGame : public Game {
public:
    const char* id() const override { return "dino_run"; }
    const char* label() const override { return "Dino Run"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;

private:
    void reset(uint32_t nowMs);

    static constexpr int kGroundY = 54;
    static constexpr int kDinoX = 14;

    float dinoY_ = 0.0f;
    float velY_ = 0.0f;
    float obsX_ = 128.0f;
    int obsW_ = 8;
    int obsH_ = 12;
    bool obsFlying_ = false;
    float speed_ = 2.6f;
    uint32_t score_ = 0;
    uint32_t best_ = 0;
    uint32_t lastTickMs_ = 0;
    bool gameOver_ = false;
};
