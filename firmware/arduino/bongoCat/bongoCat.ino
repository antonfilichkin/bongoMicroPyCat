#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "src/config.h"
#include "src/hal/TouchInput.h"
#include "src/hal/OtaManager.h"
#include "src/hal/PowerManager.h"
#include "src/hal/BatteryMonitor.h"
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

// Survives deep sleep (zeroed on power-on), so a wake returns to the last game.
RTC_DATA_ATTR uint8_t gSavedGameIdx = 0;

namespace {
Adafruit_SSD1306 gDisplay(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, -1);
TouchState       gTouch;
OtaManager       gOta;
BatteryMonitor   gBattery;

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
// The menu lists the games, then a Reboot row.
constexpr size_t kRebootItem = kGameCount;
constexpr size_t kMenuItems  = kGameCount + 1;

// Screens: the running game, the game menu (Menu pad), the info pages (Info pad).
enum class Screen : uint8_t { Game, Menu, Info };
constexpr uint8_t  kInfoPages      = 2;
constexpr uint32_t kInfoRefreshMs  = 500;
constexpr int      kMenuRows       = 5;
constexpr int      kMenuRowH       = 10;
constexpr int      kMenuTop        = 12;

Screen   gScreen          = Screen::Game;
size_t   gActiveGameIdx   = 0;
size_t   gMenuSel         = 0;
uint8_t  gInfoPage        = 0;
uint32_t gInfoDrawnMs     = 0;
uint32_t gLastFrameMs     = 0;
uint32_t gLastActivityMs  = 0;
uint8_t  gMenuTaps        = 0;   // quick Menu taps so far (escape from a running game)
uint32_t gMenuTapMs       = 0;

// ---------------------------------------------------------------- drawing ---

void drawHeader(const __FlashStringHelper* title, const char* right) {
    gDisplay.clearDisplay();
    gDisplay.setTextSize(1);
    gDisplay.setTextColor(SSD1306_WHITE);
    gDisplay.setCursor(0, 0);
    gDisplay.print(title);
    gDisplay.setCursor(DISPLAY_WIDTH - 6 * static_cast<int>(strlen(right)), 0);
    gDisplay.print(right);
    gDisplay.drawFastHLine(0, 9, DISPLAY_WIDTH, SSD1306_WHITE);
}

void drawMenu() {
    drawHeader(F("MENU"), "L/R  MENU=ok");
    // Scroll window so the selection is always visible.
    const int first = constrain(static_cast<int>(gMenuSel) - kMenuRows + 1, 0,
                                max(0, static_cast<int>(kMenuItems) - kMenuRows));
    for (int row = 0; row < kMenuRows && first + row < static_cast<int>(kMenuItems); ++row) {
        const size_t idx = first + row;
        const int y = kMenuTop + row * kMenuRowH;
        const bool sel = (idx == gMenuSel);
        if (sel) {
            gDisplay.fillRect(0, y - 1, DISPLAY_WIDTH, kMenuRowH - 1, SSD1306_WHITE);
        }
        gDisplay.setTextColor(sel ? SSD1306_BLACK : SSD1306_WHITE);
        gDisplay.setCursor(4, y);
        if (idx == kRebootItem) {
            gDisplay.print(F("Reboot"));
            continue;
        }
        gDisplay.print(kGames[idx]->label());
        if (idx == gActiveGameIdx) {
            gDisplay.setCursor(DISPLAY_WIDTH - 10, y);
            gDisplay.print('*');
        }
    }
    gDisplay.display();
}

void printDuration(uint32_t ms) {
    const unsigned long s = ms / 1000;
    char buf[16];
    if (s >= 3600) {
        snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
    } else {
        snprintf(buf, sizeof(buf), "%lu:%02lu", s / 60, s % 60);
    }
    gDisplay.print(buf);
}

void drawInfoBattery(uint32_t now) {
    drawHeader(F("BATTERY"), "< 1/2 >");
    if (!gBattery.valid()) {
        gDisplay.setCursor(0, 16);
        gDisplay.print(F("No battery reading"));
        gDisplay.setCursor(0, 30);
        gDisplay.print(F("Fit 2x220k divider:"));
        gDisplay.setCursor(0, 40);
        gDisplay.print(F("BAT+ -> D2 -> GND"));
    } else {
        const uint16_t mv = gBattery.millivolts();
        const uint8_t pct = gBattery.percent();
        char buf[8];
        gDisplay.setTextSize(2);
        snprintf(buf, sizeof(buf), "%u.%02uV", mv / 1000, (mv % 1000) / 10);
        gDisplay.setCursor(0, 14);
        gDisplay.print(buf);
        snprintf(buf, sizeof(buf), "%u%%", pct);
        gDisplay.setCursor(DISPLAY_WIDTH - 12 * static_cast<int>(strlen(buf)), 14);
        gDisplay.print(buf);
        gDisplay.setTextSize(1);

        // Gauge
        gDisplay.drawRect(0, 33, DISPLAY_WIDTH - 4, 10, SSD1306_WHITE);
        gDisplay.fillRect(DISPLAY_WIDTH - 4, 36, 3, 4, SSD1306_WHITE);
        gDisplay.fillRect(2, 35, (DISPLAY_WIDTH - 8) * pct / 100, 6, SSD1306_WHITE);
    }

    gDisplay.setCursor(0, 47);
    gDisplay.print(BatteryMonitor::usbHost() ? F("USB connected") : F("On battery"));

    gDisplay.setCursor(0, 56);
    if (gOta.isActive()) {
        gDisplay.print(F("WiFi on, no sleep"));
    } else if (IDLE_SLEEP_ENABLED) {
        const uint32_t idle = now - gLastActivityMs;
        gDisplay.print(F("Sleep in "));
        printDuration(idle >= IDLE_SLEEP_TIMEOUT_MS ? 0 : IDLE_SLEEP_TIMEOUT_MS - idle);
    }
    gDisplay.display();
}

void drawInfoSystem(uint32_t now) {
    drawHeader(F("SYSTEM"), "< 2/2 >");
    gDisplay.setCursor(0, 13);
    gDisplay.print(F("Game "));
    gDisplay.print(kGames[gActiveGameIdx]->label());

    gDisplay.setCursor(0, 22);
    gDisplay.print(F("WiFi "));
    if (gOta.isActive()) {
        gDisplay.print(OTA_SSID);
        gDisplay.print(' ');
        printDuration(gOta.remainingMs(now));
        gDisplay.setCursor(0, 31);
        gDisplay.print(F("     192.168.4.1"));
    } else {
        gDisplay.print(F("off"));
    }

    gDisplay.setCursor(0, 40);
    gDisplay.print(F("Up   "));
    printDuration(now);

    gDisplay.setCursor(0, 49);
    gDisplay.print(F("Heap "));
    gDisplay.print(ESP.getFreeHeap() / 1024);
    gDisplay.print(F("K  "));
    gDisplay.print(static_cast<int>(temperatureRead()));
    gDisplay.print(F("C"));

    gDisplay.setCursor(0, 57);
    gDisplay.print(F("FW   " __DATE__));
    gDisplay.display();
}

void drawInfo(uint32_t now) {
    if (gInfoPage == 0) {
        drawInfoBattery(now);
    } else {
        drawInfoSystem(now);
    }
    gInfoDrawnMs = now;
}

// ------------------------------------------------------------- navigation ---

void startGame(size_t idx) {
    gActiveGameIdx = idx;
    gSavedGameIdx = static_cast<uint8_t>(idx);
    gScreen = Screen::Game;
    Serial.print(F("[GAME] "));
    Serial.println(kGames[idx]->id());
    kGames[idx]->begin(gDisplay);
}

void drawRebooting() {
    gDisplay.clearDisplay();
    gDisplay.setTextSize(1);
    gDisplay.setTextColor(SSD1306_WHITE);
    gDisplay.setCursor(34, 28);
    gDisplay.print(F("Rebooting..."));
    gDisplay.display();
}

void reboot() {
    Serial.println(F("[PWR] Reboot from menu"));
    Serial.flush();
    drawRebooting();
    delay(300);
    ESP.restart();  // gSavedGameIdx is in RTC memory, so the current game resumes
}

// ------------------------------------------------------------- dashboard ---

void buildStatusJson(String& out) {
    const uint32_t now = millis();
    const char* screen = gScreen == Screen::Menu ? "menu" : gScreen == Screen::Info ? "info" : "game";
    char buf[192];
    snprintf(buf, sizeof(buf),
             "{\"game\":%u,\"screen\":\"%s\",\"bat\":{\"ok\":%s,\"mv\":%u,\"pct\":%u},\"usb\":%s,"
             "\"wifi_s\":%lu,\"up_s\":%lu,\"heap\":%lu,\"temp\":%d,",
             static_cast<unsigned>(gActiveGameIdx), screen,
             gBattery.valid() ? "true" : "false", gBattery.millivolts(), gBattery.percent(),
             BatteryMonitor::usbHost() ? "true" : "false",
             static_cast<unsigned long>(gOta.remainingMs(now) / 1000), static_cast<unsigned long>(now / 1000),
             static_cast<unsigned long>(ESP.getFreeHeap()), static_cast<int>(temperatureRead()));
    out = buf;
    out += F("\"fw\":\"" __DATE__ " " __TIME__ "\",\"games\":[");
    for (size_t i = 0; i < kGameCount; ++i) {
        if (i) out += ',';
        out += '"';
        out += kGames[i]->label();  // plain ASCII labels, nothing to escape
        out += '"';
    }
    out += F("]}");
}

bool selectGameFromWeb(size_t idx) {
    if (idx >= kGameCount) {
        return false;
    }
    startGame(idx);
    gLastActivityMs = millis();
    return true;
}

void openMenu() {
    gScreen = Screen::Menu;
    gMenuSel = gActiveGameIdx;
    drawMenu();
}

void openInfo(uint32_t now) {
    gScreen = Screen::Info;
    gInfoPage = 0;
    drawInfo(now);
}

void handleMenu() {
    // Same rule as the games: Right = up, Left = down.
    if (gTouch.right.justPressed) {
        gMenuSel = (gMenuSel + kMenuItems - 1) % kMenuItems;
        drawMenu();
    } else if (gTouch.left.justPressed) {
        gMenuSel = (gMenuSel + 1) % kMenuItems;
        drawMenu();
    } else if (gTouch.menu.justPressed) {
        if (gMenuSel == kRebootItem) {
            reboot();
        } else {
            startGame(gMenuSel);
        }
    } else if (gTouch.info.justPressed) {
        startGame(gActiveGameIdx);  // cancel: back to the current game
    }
}

void handleInfo(uint32_t now) {
    if (gTouch.left.justPressed || gTouch.right.justPressed) {
        gInfoPage = (gInfoPage + (gTouch.right.justPressed ? 1 : kInfoPages - 1)) % kInfoPages;
        drawInfo(now);
    } else if (gTouch.info.justPressed) {
        startGame(gActiveGameIdx);
    } else if (gTouch.menu.justPressed) {
        openMenu();
    } else if ((now - gInfoDrawnMs) >= kInfoRefreshMs) {
        drawInfo(now);
    }
}
} // namespace

void setup() {
    PowerManager::confirmWakeOrSleep();  // after a pad wake: needs Menu+Info held, else back to sleep
    Serial.begin(115200);
    PowerManager::initLed();

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(I2C_FREQ_HZ);

    if (!gDisplay.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println(F("[ERR] SSD1306 allocation/init failed"));
        while (true) {
            PowerManager::blinkLed(1, 250);
            delay(250);
        }
    }

    gDisplay.setRotation(DISPLAY_ROTATE);
    gDisplay.ssd1306_command(SSD1306_SETCONTRAST);
    gDisplay.ssd1306_command(DISPLAY_CONTRAST);
    gDisplay.clearDisplay();
    gDisplay.display();

    gTouch.begin();
    gBattery.begin();
    randomSeed(esp_random());

    gOta.setDashboard({
        buildStatusJson,
        []() -> const uint8_t* { return gDisplay.getBuffer(); },
        selectGameFromWeb,
        drawRebooting,
    });
    gOta.begin(millis());

    PowerManager::blinkLed(3, 25);
    startGame(gSavedGameIdx < kGameCount ? gSavedGameIdx : 0);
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
    gBattery.update(now);

    if (gTouch.anyPressed()) {
        gLastActivityMs = now;
    }

    switch (gScreen) {
    case Screen::Game: {
        Game* const game = kGames[gActiveGameIdx];
        // Mid-run the top pads are ignored, but MENU_ESCAPE_TAPS quick Menu taps still get out.
        bool escape = false;
        if (!game->topPadsEnabled() && gTouch.menu.justPressed) {
            gMenuTaps = (gMenuTaps > 0 && now - gMenuTapMs <= MENU_ESCAPE_GAP_MS) ? gMenuTaps + 1 : 1;
            gMenuTapMs = now;
            escape = gMenuTaps >= MENU_ESCAPE_TAPS;
        }
        if (escape || (game->topPadsEnabled() && gTouch.menu.justPressed)) {
            gMenuTaps = 0;
            openMenu();
        } else if (game->topPadsEnabled() && gTouch.info.justPressed) {
            openInfo(now);
        } else {
            game->update(gDisplay, gTouch, now);
        }
        break;
    }
    case Screen::Menu:
        handleMenu();
        break;
    case Screen::Info:
        handleInfo(now);
        break;
    }

    if (IDLE_SLEEP_ENABLED && !gOta.isActive() &&
        (now - gLastActivityMs) >= IDLE_SLEEP_TIMEOUT_MS) {
        PowerManager::enterDeepSleep(gDisplay);
    }
}
