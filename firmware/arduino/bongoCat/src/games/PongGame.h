#pragma once
#include "Game.h"

class PongGame : public Game {
public:
    const char* id() const override { return "pong"; }
    const char* label() const override { return "Pong"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;

private:
    void resetBall(int dirX);

    static constexpr int kPaddleW = 3;
    static constexpr int kPaddleH = 16;

    int playerY_ = 24;
    int aiY_ = 24;
    float ballX_ = 64.0f;
    float ballY_ = 32.0f;
    float vx_ = 2.0f;
    float vy_ = 1.3f;
    uint16_t scoreP_ = 0;
    uint16_t scoreAi_ = 0;
};
