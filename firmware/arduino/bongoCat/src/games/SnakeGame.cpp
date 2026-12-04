#include "SnakeGame.h"
#include "../config.h"

bool SnakeGame::hitsBody(int8_t x, int8_t y) const {
    for (int i = 0; i < len_; ++i) {
        if (body_[i].x == x && body_[i].y == y) {
            return true;
        }
    }
    return false;
}

void SnakeGame::spawnFood() {
    for (int tries = 0; tries < 64; ++tries) {
        const int8_t fx = static_cast<int8_t>(random(0, kGridW));
        const int8_t fy = static_cast<int8_t>(random(0, kGridH));
        if (!hitsBody(fx, fy)) {
            food_ = {fx, fy};
            return;
        }
    }
}

void SnakeGame::reset(uint32_t nowMs) {
    len_ = 3;
    body_[0] = {16, 7};
    body_[1] = {15, 7};
    body_[2] = {14, 7};
    dir_ = 1;
    score_ = 0;
    lastStepMs_ = nowMs;
    gameOver_ = false;
    spawnFood();
}

void SnakeGame::begin(Adafruit_SSD1306& display) {
    reset(millis());
    display.clearDisplay();
    display.display();
}

void SnakeGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) {
    if (gameOver_) {
        if (touch.anyJustPressed()) {
            reset(nowMs);
        }
        return;
    }

    if (touch.left.justPressed) {
        dir_ = (dir_ + 3) % 4; // turn left
    } else if (touch.right.justPressed) {
        dir_ = (dir_ + 1) % 4; // turn right
    }

    const uint32_t stepMs = (score_ < 15) ? (140 - score_ * 4) : 80;
    if ((nowMs - lastStepMs_) < stepMs) {
        return;
    }
    lastStepMs_ = nowMs;

    static constexpr int8_t kDx[4] = {0, 1, 0, -1};
    static constexpr int8_t kDy[4] = {-1, 0, 1, 0};

    const int8_t nx = body_[0].x + kDx[dir_];
    const int8_t ny = body_[0].y + kDy[dir_];

    if (nx < 0 || nx >= kGridW || ny < 0 || ny >= kGridH || hitsBody(nx, ny)) {
        gameOver_ = true;
    } else {
        const bool ate = (nx == food_.x && ny == food_.y);
        if (ate && len_ < kMaxLen) {
            len_++;
        }
        for (int i = len_ - 1; i > 0; --i) {
            body_[i] = body_[i - 1];
        }
        body_[0] = {nx, ny};

        if (ate) {
            score_++;
            if (score_ > best_) {
                best_ = score_;
            }
            spawnFood();
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, 0);
    display.print(F("SNAKE"));
    display.setCursor(62, 0);
    display.print(F("HI:"));
    display.print(best_);
    display.setCursor(104, 0);
    display.print(score_);
    display.drawRect(0, kHudH, DISPLAY_WIDTH, DISPLAY_HEIGHT - kHudH, SSD1306_WHITE);

    display.drawRect(kFieldX + food_.x * kCellSize, kFieldY + food_.y * kCellSize, kCellSize, kCellSize, SSD1306_WHITE);
    for (int i = 0; i < len_; ++i) {
        display.fillRect(kFieldX + body_[i].x * kCellSize, kFieldY + body_[i].y * kCellSize,
                         kCellSize - 1, kCellSize - 1, SSD1306_WHITE);
    }

    if (gameOver_) {
        display.fillRect(24, 22, 80, 22, SSD1306_BLACK);
        display.drawRect(24, 22, 80, 22, SSD1306_WHITE);
        display.setCursor(36, 26);
        display.print(F("GAME OVER"));
        display.setCursor(32, 35);
        display.print(F("TAP TO PLAY"));
    }

    display.display();
}
