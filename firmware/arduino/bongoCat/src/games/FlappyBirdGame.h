#pragma once
#include "Game.h"

class FlappyBirdGame : public Game {
public:
    const char* id() const override { return "flappy_bird"; }
    const char* label() const override { return "Flappy Bird"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;
    bool topPadsEnabled() const override { return gameOver_; }

private:
    void reset();

    static constexpr int kBirdX = 24;
    // birdY_ is the top of the bird's body; the sprite starts 2 rows higher (raised-wing room).
    static constexpr int kSpriteDy = -2;
    static constexpr uint32_t kFlapMs = 60;       // wing frame time after a tap
    static constexpr uint32_t kFlapCycleMs = 240; // one full beat: down, mid, up, mid
    static constexpr int kCapW = 2;               // pipe lip overhang on each side
    static constexpr int kCapH = 3;
    static constexpr int kGroundY = 61;           // ground line; scrolling marks below it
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
    uint32_t flapStartMs_ = 0;
    float groundX_ = 0.0f;
};
