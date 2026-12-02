#include "BongoCatGame.h"
#include "../assets/bitmaps.h"
#include "../config.h"

void BongoCatGame::begin(Adafruit_SSD1306& display) {
    lastLeft_ = 255;
    lastRight_ = 255;
    display.clearDisplay();
    display.drawBitmap(0, 0, getPawBitmap(0, 0), BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
    display.display();
}

uint8_t BongoCatGame::pawCode(const TouchChannel& ch, uint32_t nowMs) {
    if (!ch.pressed) {
        return 0;
    }
    return (ch.heldMs(nowMs) > TAP_TIMEOUT_MS) ? 2 : 1;
}

void BongoCatGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) {
    uint8_t leftCode = pawCode(touch.left, nowMs);
    uint8_t rightCode = pawCode(touch.right, nowMs);

    // Top pad triggers both paws together when neither side is pressed
    if (touch.top.pressed && leftCode == 0 && rightCode == 0) {
        const uint8_t topCode = pawCode(touch.top, nowMs);
        leftCode = topCode;
        rightCode = topCode;
    }

    if (leftCode == lastLeft_ && rightCode == lastRight_) {
        return; // Avoid redundant I2C transfers when pose has not changed
    }

    lastLeft_ = leftCode;
    lastRight_ = rightCode;

    display.clearDisplay();
    display.drawBitmap(0, 0, getPawBitmap(leftCode, rightCode), BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
    display.display();
}
