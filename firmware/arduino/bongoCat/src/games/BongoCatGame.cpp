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

// Frame codes in getPawBitmap(): 0 = paw up, 1 = paw down, 2 = paw down with impact lines.
// A fresh tap shows the impact lines; after TAP_TIMEOUT_MS of holding they go away.
uint8_t BongoCatGame::pawCode(const TouchChannel& ch, uint32_t nowMs) {
    if (!ch.pressed) {
        return 0;
    }
    return (ch.heldMs(nowMs) > TAP_TIMEOUT_MS) ? 1 : 2;
}

void BongoCatGame::update(Adafruit_SSD1306& display, const TouchState& touch, uint32_t nowMs) {
    // Touch both pads for both paws.
    const uint8_t leftCode = pawCode(touch.left, nowMs);
    const uint8_t rightCode = pawCode(touch.right, nowMs);

    if (leftCode == lastLeft_ && rightCode == lastRight_) {
        return; // Avoid redundant I2C transfers when pose has not changed
    }

    lastLeft_ = leftCode;
    lastRight_ = rightCode;

    display.clearDisplay();
    display.drawBitmap(0, 0, getPawBitmap(leftCode, rightCode), BITMAP_WIDTH, BITMAP_HEIGHT, SSD1306_WHITE);
    display.display();
}
