#include "PongGame.h"
#include "../config.h"

void PongGame::resetBall(int dirX) {
    ballX_ = DISPLAY_WIDTH / 2.0f;
    ballY_ = DISPLAY_HEIGHT / 2.0f;
    vx_ = 2.1f * dirX;
    vy_ = (random(0, 2) == 0 ? 1.2f : -1.2f);
}

void PongGame::reset() {
    playerY_ = (DISPLAY_HEIGHT - kPaddleH) / 2;
    aiY_ = playerY_;
    scoreP_ = 0;
    scoreAi_ = 0;
    gameOver_ = false;
    resetBall(1);
}

void PongGame::begin(Adafruit_SSD1306& display) {
    reset();
    display.clearDisplay();
    display.display();
}

void PongGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t) {
    if (gameOver_) {
        if (touch.anyJustPressed()) {
            reset();
        }
        return;
    }

    // Right pad = up, Left pad = down.
    if (touch.right.pressed) {
        playerY_ -= 3;
    }
    if (touch.left.pressed) {
        playerY_ += 3;
    }

    playerY_ = constrain(playerY_, 10, kBottomY - kPaddleH);

    // Simple AI paddle
    const int aiCenter = aiY_ + kPaddleH / 2;
    if (ballY_ < aiCenter - 2) {
        aiY_ -= 2;
    } else if (ballY_ > aiCenter + 2) {
        aiY_ += 2;
    }
    aiY_ = constrain(aiY_, 10, kBottomY - kPaddleH);

    ballX_ += vx_;
    ballY_ += vy_;

    if (ballY_ <= 10.0f) {
        ballY_ = 10.0f;
        vy_ = -vy_;
    } else if (ballY_ >= kBottomY - 3.0f) {
        ballY_ = kBottomY - 3.0f;
        vy_ = -vy_;
    }

    // Player paddle (left)
    if (vx_ < 0 && ballX_ <= 8.0f && ballX_ >= 4.0f &&
        ballY_ >= playerY_ - 2 && ballY_ <= playerY_ + kPaddleH + 2) {
        vx_ = -vx_ * 1.04f;
        vy_ += ((ballY_ - (playerY_ + kPaddleH / 2.0f)) / kPaddleH) * 1.4f;
    }

    // AI paddle (right)
    if (vx_ > 0 && ballX_ >= DISPLAY_WIDTH - 10.0f && ballX_ <= DISPLAY_WIDTH - 5.0f &&
        ballY_ >= aiY_ - 2 && ballY_ <= aiY_ + kPaddleH + 2) {
        vx_ = -vx_ * 1.04f;
    }

    vx_ = constrain(vx_, -4.5f, 4.5f);
    vy_ = constrain(vy_, -3.2f, 3.2f);

    if (ballX_ < 0) {
        scoreAi_++;
        resetBall(1);
    } else if (ballX_ > DISPLAY_WIDTH) {
        scoreP_++;
        resetBall(-1);
    }
    gameOver_ = (scoreP_ >= kWinScore || scoreAi_ >= kWinScore);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(44, 0);
    display.print(scoreP_);
    display.print(F(" : "));
    display.print(scoreAi_);
    display.drawFastHLine(0, 9, DISPLAY_WIDTH, SSD1306_WHITE);
    display.drawFastHLine(0, kBottomY, DISPLAY_WIDTH, SSD1306_WHITE);

    for (int y = 11; y < kBottomY - 1; y += 6) {
        display.drawFastVLine(DISPLAY_WIDTH / 2, y, 3, SSD1306_WHITE);
    }

    display.fillRect(4, playerY_, kPaddleW, kPaddleH, SSD1306_WHITE);
    display.fillRect(DISPLAY_WIDTH - 7, aiY_, kPaddleW, kPaddleH, SSD1306_WHITE);
    display.fillRect(static_cast<int>(ballX_), static_cast<int>(ballY_), 3, 3, SSD1306_WHITE);

    if (gameOver_) {
        display.fillRect(24, 22, 80, 22, SSD1306_BLACK);
        display.drawRect(24, 22, 80, 22, SSD1306_WHITE);
        display.setCursor(scoreP_ >= kWinScore ? 43 : 40, 26);
        display.print(scoreP_ >= kWinScore ? F("YOU WIN") : F("YOU LOSE"));
        display.setCursor(32, 35);
        display.print(F("TAP TO PLAY"));
    }
    display.display();
}
