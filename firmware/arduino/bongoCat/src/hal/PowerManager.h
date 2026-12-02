#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <esp_sleep.h>
#include "../config.h"

namespace PowerManager {

inline void initLed() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LED_ACTIVE_LOW ? HIGH : LOW);
}

inline void setLed(bool on) {
    const int level = LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
    digitalWrite(LED_PIN, level);
}

inline void blinkLed(uint8_t times, uint16_t intervalMs = 30) {
    for (uint8_t i = 0; i < times; ++i) {
        setLed(true);
        delay(intervalMs);
        setLed(false);
        delay(intervalMs);
    }
}

inline void enterDeepSleep(Adafruit_SSD1306& display) {
    display.clearDisplay();
    display.display();
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    setLed(false);

#ifdef CONFIG_IDF_TARGET_ESP32C3
    const uint64_t wakeMask =
        (1ULL << TOUCH_L_PIN) | (1ULL << TOUCH_R_PIN) | (1ULL << TOUCH_TOP_PIN);
    const esp_deepsleep_gpio_wake_up_mode_t wakeMode =
        TOUCH_ACTIVE_HIGH ? ESP_GPIO_WAKEUP_GPIO_HIGH : ESP_GPIO_WAKEUP_GPIO_LOW;
    esp_deep_sleep_enable_gpio_wakeup(wakeMask, wakeMode);
#endif

    Serial.println(F("[PWR] Entering deep sleep"));
    Serial.flush();
    esp_deep_sleep_start();
}

} // namespace PowerManager
