#pragma once
#include "Game.h"

class SnakeGame : public Game {
public:
    const char* id() const override { return "snake"; }
    const char* label() const override { return "Snake"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;
    bool topPadsEnabled() const override { return gameOver_; }

private:
    struct Cell {
        int8_t x;
        int8_t y;
    };

    void reset(uint32_t nowMs);
    void spawnFood();
    bool hitsBody(int8_t x, int8_t y) const;

    static constexpr int kCellSize = 4;
    static constexpr int kHudH = 8;
    // Border: 1 px frame from y = kHudH to the bottom edge, 1 px gap, then the grid.
    static constexpr int kFieldX = 2;
    static constexpr int kFieldY = kHudH + 2;
    static constexpr int kGridW = 31;  // (128 - 2*2) / 4
    static constexpr int kGridH = 13;  // (64 - 8 - 2*2) / 4
    static constexpr int kMaxLen = 128;

    Cell body_[kMaxLen]{};
    int len_ = 3;
    int8_t dir_ = 1; // 0=up, 1=right, 2=down, 3=left
    Cell food_{10, 7};
    uint32_t lastStepMs_ = 0;
    uint16_t score_ = 0;
    uint16_t best_ = 0;
    bool gameOver_ = false;
};
