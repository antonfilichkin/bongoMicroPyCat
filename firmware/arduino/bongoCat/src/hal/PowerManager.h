#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <esp_sleep.h>
#include <esp_idf_version.h>
#include "../config.h"

namespace PowerManager {

inline void initLed() {
    if (LED_PIN < 0) return;
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LED_ACTIVE_LOW ? HIGH : LOW);
}

inline void setLed(bool on) {
    if (LED_PIN < 0) return;
    const int level = LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
    digitalWrite(LED_PIN, level);
}

inline void blinkLed(uint8_t times, uint16_t intervalMs = 30) {
    if (LED_PIN < 0) return;
    for (uint8_t i = 0; i < times; ++i) {
        setLed(true);
        delay(intervalMs);
        setLed(false);
        delay(intervalMs);
    }
}

// Wake pins are the two top-edge pads (Menu/Info). Only GPIO0-5 (RTC domain)
// can wake the ESP32-C3 from deep sleep, so the game pads are not wake sources.
static_assert(TOUCH_MENU_PIN <= 5 && TOUCH_INFO_PIN <= 5,
              "Deep-sleep wake pins must be GPIO0-5 on ESP32-C3");
constexpr uint64_t kWakeMask = (1ULL << TOUCH_MENU_PIN) | (1ULL << TOUCH_INFO_PIN);

inline bool padHeld(int pin) {
    return (digitalRead(pin) == HIGH) == TOUCH_ACTIVE_HIGH;
}

// Arms GPIO wake on the given pins and sleeps. The C3 wakes when ANY of them is active.
[[noreturn]] inline void sleepWithWakeMask(uint64_t wakeMask) {
#ifdef CONFIG_IDF_TARGET_ESP32C3
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
    // ESP-IDF 6.x (arduino-esp32 4.x) renamed the deep-sleep GPIO wakeup API
    const esp_sleep_gpio_wake_up_mode_t wakeMode =
        TOUCH_ACTIVE_HIGH ? ESP_GPIO_WAKEUP_GPIO_HIGH : ESP_GPIO_WAKEUP_GPIO_LOW;
    esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(wakeMask, wakeMode);
#else
    const esp_deepsleep_gpio_wake_up_mode_t wakeMode =
        TOUCH_ACTIVE_HIGH ? ESP_GPIO_WAKEUP_GPIO_HIGH : ESP_GPIO_WAKEUP_GPIO_LOW;
    esp_deep_sleep_enable_gpio_wakeup(wakeMask, wakeMode);
#endif
#endif
    esp_deep_sleep_start();
}

inline void enterDeepSleep(Adafruit_SSD1306& display) {
    display.clearDisplay();
    display.display();
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    setLed(false);

    Serial.println(F("[PWR] Entering deep sleep"));
    Serial.flush();
    sleepWithWakeMask(kWakeMask);
}

// Call first thing in setup(). After a GPIO wake (one top pad is enough for the
// hardware) it requires Menu AND Info held together within WAKE_CONFIRM_MS; if
// that doesn't happen it goes straight back to sleep, before the display or WiFi
// are touched (the display is still off from enterDeepSleep). Blocking is fine
// here: nothing else is running yet.
inline bool wokeFromGpio() {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
    // IDF 6 returns a bitmap of all causes; the single-cause getter is deprecated.
    return (esp_sleep_get_wakeup_causes() & (1UL << ESP_SLEEP_WAKEUP_GPIO)) != 0;
#else
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
#endif
}

inline void confirmWakeOrSleep() {
    if (!WAKE_NEEDS_BOTH_PADS || !wokeFromGpio()) {
        return;  // power-on, RESET, software restart: always boot
    }
    const uint8_t mode = TOUCH_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP;
    pinMode(TOUCH_MENU_PIN, mode);
    pinMode(TOUCH_INFO_PIN, mode);

    const uint32_t start = millis();
    while (millis() - start < WAKE_CONFIRM_MS) {
        if (padHeld(TOUCH_MENU_PIN) && padHeld(TOUCH_INFO_PIN)) {
            return;  // both top pads: wake up
        }
        delay(5);
    }

    // Not confirmed. Give a held pad time to be released: a pad still held when
    // we sleep would wake the chip again at once.
    const uint32_t waitStart = millis();
    while ((padHeld(TOUCH_MENU_PIN) || padHeld(TOUCH_INFO_PIN)) &&
           millis() - waitStart < WAKE_RELEASE_WAIT_MS) {
        delay(10);
    }
    if (padHeld(TOUCH_MENU_PIN) && padHeld(TOUCH_INFO_PIN)) {
        return;  // got both after all (and sleeping now would leave no wake pin)
    }
    uint64_t mask = kWakeMask;
    if (padHeld(TOUCH_MENU_PIN)) mask &= ~(1ULL << TOUCH_MENU_PIN);
    if (padHeld(TOUCH_INFO_PIN)) mask &= ~(1ULL << TOUCH_INFO_PIN);
    sleepWithWakeMask(mask);  // a pad still held is left out until the next sleep
}

} // namespace PowerManager
