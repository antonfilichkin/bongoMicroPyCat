#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "src/config.h"
#include "src/hal/TouchInput.h"
#include "src/hal/OtaManager.h"
#include "src/hal/PowerManager.h"
#include "src/games/Game.h"
#include "src/games/BongoCatGame.h"
#include "src/games/DinoRunGame.h"
#include "src/games/PongGame.h"
#include "src/games/FlappyBirdGame.h"
#include "src/games/SnakeGame.h"

// Explicit prototypes keep the .ino preprocessor from inserting them
// inside the anonymous namespace below.
void setup();
void loop();

namespace {
Adafruit_SSD1306 gDisplay(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, -1);
TouchState       gTouch;
OtaManager       gOta;

BongoCatGame     gBongoCat;
DinoRunGame      gDinoRun;
PongGame         gPong;
FlappyBirdGame   gFlappyBird;
SnakeGame        gSnake;

Game* const kGames[] = {
    &gBongoCat,
    &gDinoRun,
    &gPong,
    &gFlappyBird,
    &gSnake,
};
constexpr size_t kGameCount = sizeof(kGames) / sizeof(kGames[0]);

size_t   gActiveGameIdx  = 0;
uint32_t gLastFrameMs    = 0;
uint32_t gLastActivityMs = 0;
uint32_t gMenuComboMs    = 0;

size_t runGameSelector(size_t currentIdx) {
    size_t idx = currentIdx;
    auto renderMenu = [&](size_t selected) {
        gDisplay.clearDisplay();
        gDisplay.setTextSize(1);
        gDisplay.setTextColor(SSD1306_WHITE);
        gDisplay.setCursor(28, 4);
        gDisplay.print(F("SELECT GAME"));
        gDisplay.drawFastHLine(0, 14, DISPLAY_WIDTH, SSD1306_WHITE);

        gDisplay.setCursor(10, 28);
        gDisplay.print(F("> "));
        gDisplay.print(kGames[selected]->label());

        gDisplay.setCursor(4, 48);
        gDisplay.print(F("L:Prev  R:Next"));
        gDisplay.setCursor(28, 56);
        gDisplay.print(F("TOP:Confirm"));
        gDisplay.display();
    };

    renderMenu(idx);
    // Wait for initial L+Top release before accepting menu input
    while (true) {
        const uint32_t now = millis();
        gTouch.update(now);
        gOta.handle(now);
        if (!gTouch.left.pressed && !gTouch.top.pressed) {
            break;
        }
        delay(20);
    }

    while (true) {
        const uint32_t now = millis();
        gTouch.update(now);
        gOta.handle(now);

        if (gTouch.left.justPressed) {
            idx = (idx + kGameCount - 1) % kGameCount;
            renderMenu(idx);
        } else if (gTouch.right.justPressed) {
            idx = (idx + 1) % kGameCount;
            renderMenu(idx);
        } else if (gTouch.top.justPressed) {
            break;
        }
        delay(20);
    }
    return idx;
}

bool checkBootSelectorHold() {
    const uint32_t start = millis();
    while ((millis() - start) < GAME_SELECT_HOLD_MS) {
        gTouch.update(millis());
        if (!(gTouch.left.pressed && gTouch.top.pressed)) {
            return false;
        }
        delay(25);
    }
    return true;
}
} // namespace

void setup() {
    Serial.begin(115200);
    PowerManager::initLed();

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(I2C_FREQ_HZ);

    if (!gDisplay.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println(F("[ERR] SSD1306 allocation/init failed"));
        while (true) {
            PowerManager::blinkLed(1, 250);
        }
    }

    gDisplay.setRotation(DISPLAY_ROTATE);
    gDisplay.ssd1306_command(SSD1306_SETCONTRAST);
    gDisplay.ssd1306_command(DISPLAY_CONTRAST);
    gDisplay.clearDisplay();
    gDisplay.display();

    gTouch.begin();
    randomSeed(esp_random());

    const uint32_t now = millis();
    gOta.begin(now);

    if (checkBootSelectorHold()) {
        gActiveGameIdx = runGameSelector(0);
    }

    PowerManager::blinkLed(3, 25);
    Serial.print(F("[BOOT] Starting game: "));
    Serial.println(kGames[gActiveGameIdx]->id());

    kGames[gActiveGameIdx]->begin(gDisplay);
    gLastFrameMs = millis();
    gLastActivityMs = gLastFrameMs;
}

void loop() {
    const uint32_t now = millis();
    gOta.handle(now);

    if ((now - gLastFrameMs) < TARGET_FRAME_MS) {
        delay(1);
        return;
    }
    gLastFrameMs = now;

    gTouch.update(now);

    if (gTouch.anyPressed()) {
        gLastActivityMs = now;
    }

    // Hold Left + Top in-game for 2 s to switch games anytime
    if (gTouch.left.pressed && gTouch.top.pressed) {
        if (gMenuComboMs == 0) {
            gMenuComboMs = now;
        } else if ((now - gMenuComboMs) >= GAME_SELECT_HOLD_MS) {
            gMenuComboMs = 0;
            gActiveGameIdx = runGameSelector(gActiveGameIdx);
            kGames[gActiveGameIdx]->begin(gDisplay);
            gLastActivityMs = millis();
            return;
        }
    } else {
        gMenuComboMs = 0;
    }

    kGames[gActiveGameIdx]->update(gDisplay, gTouch, now);

    if (IDLE_SLEEP_ENABLED && !gOta.isActive() &&
        (now - gLastActivityMs) >= IDLE_SLEEP_TIMEOUT_MS) {
        PowerManager::enterDeepSleep(gDisplay);
    }
}
