#pragma once
#include <Arduino.h>
#include "../config.h"

struct TouchChannel {
    int pin = -1;
    bool pressed = false;
    bool justPressed = false;
    bool justReleased = false;
    bool rawLast = false;
    uint32_t rawChangeMs = 0;
    uint32_t pressStartMs = 0;

    void begin(int gpio) {
        pin = gpio;
        // Pull-down keeps an unconnected/unplugged TTP223 input from floating
        // into phantom touches; the TTP223's push-pull output overrides it.
        pinMode(pin, TOUCH_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
        pressed = readRaw();
        rawLast = pressed;
        justPressed = false;
        justReleased = false;
        pressStartMs = pressed ? millis() : 0;
    }

    bool readRaw() const {
        const int v = digitalRead(pin);
        return TOUCH_ACTIVE_HIGH ? (v == HIGH) : (v == LOW);
    }

    void update(uint32_t nowMs) {
        const bool raw = readRaw();
        bool next = pressed;

        if (TOUCH_ACTIVE_HIGH) {
            // TTP223 output is already hardware-debounced.
            next = raw;
        } else {
            if (raw != rawLast) {
                rawLast = raw;
                rawChangeMs = nowMs;
            }
            if ((nowMs - rawChangeMs) >= BUTTON_DEBOUNCE_DELAY_MS) {
                next = raw;
            }
        }

        justPressed = (!pressed && next);
        justReleased = (pressed && !next);
        if (justPressed) {
            pressStartMs = nowMs;
        }
        pressed = next;
    }

    uint32_t heldMs(uint32_t nowMs) const {
        return pressed ? (nowMs - pressStartMs) : 0;
    }
};

struct TouchState {
    TouchChannel left;
    TouchChannel right;
    TouchChannel top;

    void begin() {
        left.begin(TOUCH_L_PIN);
        right.begin(TOUCH_R_PIN);
        top.begin(TOUCH_TOP_PIN);
    }

    void update(uint32_t nowMs) {
        left.update(nowMs);
        right.update(nowMs);
        top.update(nowMs);
    }

    bool anyPressed() const {
        return left.pressed || right.pressed || top.pressed;
    }

    bool anyJustPressed() const {
        return left.justPressed || right.justPressed || top.justPressed;
    }
};
