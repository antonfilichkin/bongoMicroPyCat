#include "DinoRunGame.h"
#include "../config.h"

void DinoRunGame::reset(uint32_t nowMs) {
    dinoY_ = 0.0f;
    velY_ = 0.0f;
    obsX_ = DISPLAY_WIDTH + 10.0f;
    obsW_ = 7;
    obsH_ = 12;
    obsFlying_ = false;
    speed_ = 2.6f;
    score_ = 0;
    lastTickMs_ = nowMs;
    gameOver_ = false;
}

void DinoRunGame::begin(Adafruit_SSD1306& display) {
    reset(millis());
    display.clearDisplay();
    display.display();
}

void DinoRunGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) {
    if (gameOver_) {
        if (touch.anyJustPressed()) {
            reset(nowMs);
        }
        return;
    }

    const bool ducking = touch.right.pressed && dinoY_ <= 0.1f;
    if ((touch.left.justPressed || touch.top.justPressed) && dinoY_ <= 0.1f) {
        velY_ = 5.4f;
    }

    // Physics
    dinoY_ += velY_;
    velY_ -= 0.55f;
    if (dinoY_ < 0.0f) {
        dinoY_ = 0.0f;
        velY_ = 0.0f;
    }

    // Obstacle movement
    obsX_ -= speed_;
    if (obsX_ + obsW_ < 0) {
        obsX_ = DISPLAY_WIDTH + random(10, 45);
        obsFlying_ = (score_ > 150) && (random(0, 4) == 0);
        obsW_ = obsFlying_ ? 10 : random(6, 11);
        obsH_ = obsFlying_ ? 7 : random(9, 15);
        if (speed_ < 5.5f) {
            speed_ += 0.08f;
        }
    }

    if ((nowMs - lastTickMs_) >= 80) {
        lastTickMs_ = nowMs;
        score_++;
        if (score_ > best_) {
            best_ = score_;
        }
    }

    // Collision check
    const int dinoW = ducking ? 12 : 9;
    const int dinoH = ducking ? 8 : 14;
    const int dinoTop = kGroundY - dinoH - static_cast<int>(dinoY_);
    const int dinoBottom = dinoTop + dinoH;

    const int obsTop = obsFlying_ ? (kGroundY - 19) : (kGroundY - obsH_);
    const int obsBottom = obsTop + obsH_;
    const int obsLeft = static_cast<int>(obsX_);
    const int obsRight = obsLeft + obsW_;

    const bool hitX = (kDinoX + dinoW - 2) > obsLeft && (kDinoX + 2) < obsRight;
    const bool hitY = (dinoBottom - 1) > obsTop && (dinoTop + 1) < obsBottom;
    if (hitX && hitY) {
        gameOver_ = true;
    }

    // Render
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, 2);
    display.print(F("DINO"));
    display.setCursor(62, 2);
    display.print(F("HI:"));
    display.print(best_);
    display.setCursor(102, 2);
    display.print(score_);

    display.drawFastHLine(0, kGroundY, DISPLAY_WIDTH, SSD1306_WHITE);
    display.fillRect(kDinoX, dinoTop, dinoW, dinoH, SSD1306_WHITE);
    display.fillRect(obsLeft, obsTop, obsW_, obsH_, SSD1306_WHITE);

    if (gameOver_) {
        display.fillRect(24, 20, 80, 22, SSD1306_BLACK);
        display.drawRect(24, 20, 80, 22, SSD1306_WHITE);
        display.setCursor(36, 24);
        display.print(F("GAME OVER"));
        display.setCursor(32, 33);
        display.print(F("TAP TO PLAY"));
    }

    display.display();
}
