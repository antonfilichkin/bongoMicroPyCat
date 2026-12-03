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

inline void enterDeepSleep(Adafruit_SSD1306& display) {
    display.clearDisplay();
    display.display();
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    setLed(false);

#ifdef CONFIG_IDF_TARGET_ESP32C3
    // Wake on the two game pads under the display. Only GPIO0-5 (RTC domain)
    // can wake the ESP32-C3 from deep sleep, so Menu/Info are not wake sources.
    const uint64_t wakeMask = (1ULL << TOUCH_L_PIN) | (1ULL << TOUCH_R_PIN);
    static_assert(TOUCH_L_PIN <= 5 && TOUCH_R_PIN <= 5,
                  "Deep-sleep wake pins must be GPIO0-5 on ESP32-C3");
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

    Serial.println(F("[PWR] Entering deep sleep"));
    Serial.flush();
    esp_deep_sleep_start();
}

} // namespace PowerManager
