#include "FlappyBirdGame.h"
#include "../assets/flappy_sprites.h"
#include "../config.h"

namespace {

bool overlaps(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

} // namespace

void FlappyBirdGame::reset() {
    birdY_ = 28.0f;
    velY_ = 0.0f;
    pipeX_ = DISPLAY_WIDTH + 10.0f;
    gapTop_ = random(10 + kCapH, DISPLAY_HEIGHT - kGapH - 8);  // lip stays below the HUD line
    scoredPipe_ = false;
    score_ = 0;
    gameOver_ = false;
    flapStartMs_ = 0;
    groundX_ = 0.0f;
}

void FlappyBirdGame::begin(Adafruit_SSD1306& display) {
    reset();
    display.clearDisplay();
    display.display();
}

void FlappyBirdGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) {
    if (gameOver_) {
        if (touch.anyJustPressed()) {
            reset();
        }
        return;
    }

    if (touch.anyJustPressed()) {
        velY_ = -2.8f;
        flapStartMs_ = nowMs;
    }

    velY_ += 0.25f;
    if (velY_ > 3.5f) {
        velY_ = 3.5f;
    }
    birdY_ += velY_;

    pipeX_ -= 1.8f;
    groundX_ += 1.8f;
    if (pipeX_ + kPipeW < 0) {
        pipeX_ = DISPLAY_WIDTH + 4.0f;
        gapTop_ = random(10 + kCapH, DISPLAY_HEIGHT - kGapH - 8);  // lip stays below the HUD line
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

    // Hitbox: the body (sprite rows 3-7, cols 1-11), not the wing tips.
    const int hx = kBirdX + 1;
    const int hy = by + 1;
    const int hw = 10;
    const int hh = 5;
    const int gapBottom = gapTop_ + kGapH;
    if (hy < 9 || hy + hh > kGroundY) {
        gameOver_ = true;
    }
    if (overlaps(hx, hy, hw, hh, px, 9, kPipeW, gapTop_ - 9) ||                              // top pipe
        overlaps(hx, hy, hw, hh, px - kCapW, gapTop_ - kCapH, kPipeW + 2 * kCapW, kCapH) ||   // its lip
        overlaps(hx, hy, hw, hh, px - kCapW, gapBottom, kPipeW + 2 * kCapW, kCapH) ||         // bottom lip
        overlaps(hx, hy, hw, hh, px, gapBottom, kPipeW, kGroundY - gapBottom)) {              // bottom pipe
        gameOver_ = true;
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

    // Pipes with a lip at the gap
    display.fillRect(px, 9, kPipeW, gapTop_ - 9, SSD1306_WHITE);
    display.fillRect(px - kCapW, gapTop_ - kCapH, kPipeW + 2 * kCapW, kCapH, SSD1306_WHITE);
    display.fillRect(px - kCapW, gapBottom, kPipeW + 2 * kCapW, kCapH, SSD1306_WHITE);
    display.fillRect(px, gapBottom, kPipeW, kGroundY - gapBottom, SSD1306_WHITE);

    // Ground line with marks scrolling at pipe speed
    display.drawFastHLine(0, kGroundY, DISPLAY_WIDTH, SSD1306_WHITE);
    for (int x = -(static_cast<int>(groundX_) % 8); x < DISPLAY_WIDTH; x += 8) {
        display.drawPixel(x + 2, kGroundY + 2, SSD1306_WHITE);
        display.drawPixel(x + 3, kGroundY + 1, SSD1306_WHITE);
    }

    // Bird: a full wing beat after each tap, wing up while falling, level while rising.
    const uint8_t* birdBmp;
    const uint32_t sinceFlap = nowMs - flapStartMs_;
    if (flapStartMs_ != 0 && sinceFlap < kFlapCycleMs) {
        static const uint8_t* const kBeat[] = {FLAP_BIRD_DOWN, FLAP_BIRD_MID, FLAP_BIRD_UP, FLAP_BIRD_MID};
        birdBmp = kBeat[sinceFlap / kFlapMs];
    } else {
        birdBmp = (velY_ > 0.5f) ? FLAP_BIRD_UP : FLAP_BIRD_MID;
    }
    display.drawBitmap(kBirdX, by + kSpriteDy, birdBmp, FLAP_BIRD_W, FLAP_BIRD_H, SSD1306_WHITE);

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
