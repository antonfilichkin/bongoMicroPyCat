#include "DinoRunGame.h"
#include "../assets/dino_sprites.h"
#include "../config.h"

namespace {

struct Box {
    int left, top, right, bottom;  // right/bottom exclusive
};

bool overlaps(const Box& a, const Box& b) {
    return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
}

} // namespace

int DinoRunGame::obstacleW() const {
    switch (obs_) {
    case Obstacle::CactusSmall: return CACTUS_SMALL_W;
    case Obstacle::CactusTall:  return CACTUS_TALL_W;
    case Obstacle::CactusPair:  return CACTUS_PAIR_W;
    case Obstacle::Bird:        return BIRD1_W;
    }
    return CACTUS_SMALL_W;
}

int DinoRunGame::obstacleH() const {
    switch (obs_) {
    case Obstacle::CactusSmall: return CACTUS_SMALL_H;
    case Obstacle::CactusTall:  return CACTUS_TALL_H;
    case Obstacle::CactusPair:  return CACTUS_PAIR_H;
    case Obstacle::Bird:        return BIRD1_H;
    }
    return CACTUS_SMALL_H;
}

int DinoRunGame::obstacleTop() const {
    return (obs_ == Obstacle::Bird) ? kBirdTop : (kGroundY + 1 - obstacleH());
}

void DinoRunGame::spawnObstacle() {
    const bool birds = score_ > 150;
    const long pick = random(0, birds ? 5 : 3);
    obs_ = (pick >= 3) ? Obstacle::Bird : static_cast<Obstacle>(pick);
    obsX_ = DISPLAY_WIDTH + random(10, 45);
}

void DinoRunGame::reset(uint32_t nowMs) {
    dinoY_ = 0.0f;
    velY_ = 0.0f;
    obs_ = Obstacle::CactusSmall;
    obsX_ = DISPLAY_WIDTH + 10.0f;
    groundX_ = 0.0f;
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

    const bool onGround = dinoY_ <= 0.1f;
    // Right pad = up (jump), Left pad = down (duck).
    const bool ducking = touch.left.pressed && onGround;
    if (touch.right.justPressed && onGround) {
        velY_ = 5.4f;
    }

    // Physics
    dinoY_ += velY_;
    velY_ -= 0.55f;
    if (dinoY_ < 0.0f) {
        dinoY_ = 0.0f;
        velY_ = 0.0f;
    }

    // World movement
    obsX_ -= speed_;
    groundX_ += speed_;
    if (obsX_ + obstacleW() < 0) {
        spawnObstacle();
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

    // Dino pose: legs alternate while running, still in the air.
    const bool legPhase = ((nowMs / kRunFrameMs) & 1) != 0;
    const uint8_t* dinoBmp;
    int dinoW, dinoH;
    if (ducking) {
        dinoBmp = legPhase ? DINO_DUCK2 : DINO_DUCK1;
        dinoW = DINO_DUCK1_W;
        dinoH = DINO_DUCK1_H;
    } else {
        dinoBmp = !onGround ? DINO_STAND : (legPhase ? DINO_RUN2 : DINO_RUN1);
        dinoW = DINO_STAND_W;
        dinoH = DINO_STAND_H;
    }
    const int dinoTop = kGroundY + 1 - dinoH - static_cast<int>(dinoY_);

    // Collision: boxes inset from the sprite edges so near misses through empty corners don't count.
    const Box dinoBox = ducking
        ? Box{kDinoX + 1, dinoTop + 1, kDinoX + dinoW - 1, dinoTop + dinoH}
        : Box{kDinoX + 3, dinoTop + 1, kDinoX + dinoW - 3, dinoTop + dinoH};
    const int obsLeft = static_cast<int>(obsX_);
    const int obsTop = obstacleTop();
    const Box obsBox = (obs_ == Obstacle::Bird)
        ? Box{obsLeft + 1, obsTop + 2, obsLeft + obstacleW() - 1, obsTop + obstacleH() - 1}
        : Box{obsLeft + 1, obsTop + 1, obsLeft + obstacleW() - 1, kGroundY + 1};
    if (overlaps(dinoBox, obsBox)) {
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

    // Ground line with scrolling pebbles underneath.
    display.drawFastHLine(0, kGroundY, DISPLAY_WIDTH, SSD1306_WHITE);
    const int shift = static_cast<int>(groundX_) % 32;
    for (int x = -shift; x < DISPLAY_WIDTH; x += 32) {
        display.drawPixel(x + 5, kGroundY + 3, SSD1306_WHITE);
        display.drawFastHLine(x + 17, kGroundY + 2, 2, SSD1306_WHITE);
        display.drawPixel(x + 26, kGroundY + 5, SSD1306_WHITE);
    }

    switch (obs_) {
    case Obstacle::CactusSmall:
        display.drawBitmap(obsLeft, obsTop, CACTUS_SMALL, CACTUS_SMALL_W, CACTUS_SMALL_H, SSD1306_WHITE);
        break;
    case Obstacle::CactusTall:
        display.drawBitmap(obsLeft, obsTop, CACTUS_TALL, CACTUS_TALL_W, CACTUS_TALL_H, SSD1306_WHITE);
        break;
    case Obstacle::CactusPair:
        display.drawBitmap(obsLeft, obsTop, CACTUS_PAIR, CACTUS_PAIR_W, CACTUS_PAIR_H, SSD1306_WHITE);
        break;
    case Obstacle::Bird:
        display.drawBitmap(obsLeft, obsTop, ((nowMs / kBirdFrameMs) & 1) ? BIRD2 : BIRD1,
                           BIRD1_W, BIRD1_H, SSD1306_WHITE);
        break;
    }

    display.drawBitmap(kDinoX, dinoTop, dinoBmp, dinoW, dinoH, SSD1306_WHITE);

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
