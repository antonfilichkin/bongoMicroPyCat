#include "FlappyBirdGame.h"
#include "../config.h"

void FlappyBirdGame::reset() {
    birdY_ = 28.0f;
    velY_ = 0.0f;
    pipeX_ = DISPLAY_WIDTH + 10.0f;
    gapTop_ = random(10, DISPLAY_HEIGHT - kGapH - 8);
    scoredPipe_ = false;
    score_ = 0;
    gameOver_ = false;
}

void FlappyBirdGame::begin(Adafruit_SSD1306& display) {
    reset();
    display.clearDisplay();
    display.display();
}

void FlappyBirdGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t) {
    if (gameOver_) {
        if (touch.anyJustPressed()) {
            reset();
        }
        return;
    }

    if (touch.left.justPressed || touch.right.justPressed || touch.top.justPressed) {
        velY_ = -2.8f;
    }

    velY_ += 0.25f;
    if (velY_ > 3.5f) {
        velY_ = 3.5f;
    }
    birdY_ += velY_;

    pipeX_ -= 1.8f;
    if (pipeX_ + kPipeW < 0) {
        pipeX_ = DISPLAY_WIDTH + 4.0f;
        gapTop_ = random(10, DISPLAY_HEIGHT - kGapH - 8);
        scoredPipe_ = false;
    }

    if (!scoredPipe_ && pipeX_ + kPipeW < kBirdX) {
        scoredPipe_ = true;
        score_++;
        if (score_ > best_) {
            best_ = score_;
        }
    }

    const int by = static_cast<int>(birdY_);
    const int px = static_cast<int>(pipeX_);

    if (by < 8 || by + kBirdSize >= DISPLAY_HEIGHT) {
        gameOver_ = true;
    }
    if ((kBirdX + kBirdSize) > px && kBirdX < (px + kPipeW)) {
        if (by < gapTop_ || (by + kBirdSize) > (gapTop_ + kGapH)) {
            gameOver_ = true;
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, 0);
    display.print(F("FLAPPY"));
    display.setCursor(64, 0);
    display.print(F("HI:"));
    display.print(best_);
    display.setCursor(104, 0);
    display.print(score_);
    display.drawFastHLine(0, 8, DISPLAY_WIDTH, SSD1306_WHITE);

    // Pipes
    display.fillRect(px, 9, kPipeW, gapTop_ - 9, SSD1306_WHITE);
    display.fillRect(px, gapTop_ + kGapH, kPipeW, DISPLAY_HEIGHT - (gapTop_ + kGapH), SSD1306_WHITE);

    // Bird
    display.fillRect(kBirdX, by, kBirdSize, kBirdSize, SSD1306_WHITE);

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
