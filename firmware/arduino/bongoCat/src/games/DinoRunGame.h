#pragma once
#include "Game.h"

class DinoRunGame : public Game {
public:
    const char* id() const override { return "dino_run"; }
    const char* label() const override { return "Dino Run"; }
    void begin(Adafruit_SSD1306& display) override;
    void update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) override;
    bool topPadsEnabled() const override { return gameOver_; }

private:
    enum class Obstacle : uint8_t { CactusSmall, CactusTall, CactusPair, Bird };

    void reset(uint32_t nowMs);
    void spawnObstacle();
    int obstacleW() const;
    int obstacleH() const;
    int obstacleTop() const;

    static constexpr int kGroundY = 54;
    static constexpr int kDinoX = 10;
    static constexpr int kBirdTop = kGroundY - 19;  // clears a ducking dino, hits a standing one
    static constexpr uint32_t kRunFrameMs = 100;     // leg swap
    static constexpr uint32_t kBirdFrameMs = 160;    // wing flap

    float dinoY_ = 0.0f;
    float velY_ = 0.0f;
    float obsX_ = 128.0f;
    Obstacle obs_ = Obstacle::CactusSmall;
    float groundX_ = 0.0f;
    float speed_ = 2.6f;
    uint32_t score_ = 0;
    uint32_t best_ = 0;
    uint32_t lastTickMs_ = 0;
    bool gameOver_ = false;
};
