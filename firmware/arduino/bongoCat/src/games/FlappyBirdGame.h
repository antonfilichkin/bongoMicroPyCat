#pragma once
#include "Game.h"

class FlappyBirdGame : public Game {
public:
    const char* id() const override { return "flappy_bird"; }
    const char* label() const override { return "Flappy Bird"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;

private:
    void reset();

    static constexpr int kBirdX = 24;
    static constexpr int kBirdSize = 5;
    static constexpr int kPipeW = 10;
    static constexpr int kGapH = 22;

    float birdY_ = 28.0f;
    float velY_ = 0.0f;
    float pipeX_ = 128.0f;
    int gapTop_ = 16;
    bool scoredPipe_ = false;
    uint16_t score_ = 0;
    uint16_t best_ = 0;
    bool gameOver_ = false;
};
