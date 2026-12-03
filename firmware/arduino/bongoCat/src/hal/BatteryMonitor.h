#pragma once
#include <Arduino.h>
#include "../config.h"

// Battery voltage via a resistor divider on BATTERY_ADC_PIN.
// The XIAO ESP32C3 has no on-board battery sense, so without the divider
// fitted the reading is invalid and the info screen says so.
class BatteryMonitor {
public:
    void begin() {
        if (!BATTERY_SENSE_ENABLED) return;
        pinMode(BATTERY_ADC_PIN, INPUT);
        filteredMv_ = sampleMv();
        lastSampleMs_ = millis();
    }

    // Call often; samples at most every kSampleIntervalMs.
    void update(uint32_t nowMs) {
        if (!BATTERY_SENSE_ENABLED || (nowMs - lastSampleMs_) < kSampleIntervalMs) return;
        lastSampleMs_ = nowMs;
        const float mv = sampleMv();
        // Exponential smoothing; snap on big jumps (battery (un)plugged).
        filteredMv_ = (fabsf(mv - filteredMv_) > 300.0f) ? mv : filteredMv_ + 0.2f * (mv - filteredMv_);
    }

    bool valid() const {
        return BATTERY_SENSE_ENABLED && filteredMv_ >= BATTERY_MIN_VALID_MV;
    }

    uint16_t millivolts() const { return static_cast<uint16_t>(filteredMv_ + 0.5f); }

    // Resting LiPo voltage -> state of charge (approximate; reads high while charging).
    uint8_t percent() const {
        static constexpr uint16_t kMv[]  = {3300, 3500, 3600, 3700, 3750, 3800, 3850, 3900, 4000, 4100, 4200};
        static constexpr uint8_t  kPct[] = {   0,    5,   10,   20,   30,   40,   50,   60,   75,   90,  100};
        const uint16_t mv = millivolts();
        if (mv <= kMv[0]) return 0;
        for (size_t i = 1; i < sizeof(kMv) / sizeof(kMv[0]); ++i) {
            if (mv <= kMv[i]) {
                return kPct[i - 1] + (kPct[i] - kPct[i - 1]) * (mv - kMv[i - 1]) / (kMv[i] - kMv[i - 1]);
            }
        }
        return 100;
    }

    // True while USB data lines see a host (PC/phone). A wall charger without
    // data does not count, so this is "plugged into a computer", not "charging".
    static bool usbHost() {
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
        return HWCDC::isPlugged();
#else
        return false;
#endif
    }

private:
    static constexpr uint32_t kSampleIntervalMs = 500;
    static constexpr int      kSamples = 16;

    static float sampleMv() {
        uint32_t sum = 0;
        for (int i = 0; i < kSamples; ++i) {
            sum += analogReadMilliVolts(BATTERY_ADC_PIN);
        }
        return (static_cast<float>(sum) / kSamples) * BATTERY_DIVIDER * BATTERY_CALIBRATION;
    }

    float    filteredMv_ = 0.0f;
    uint32_t lastSampleMs_ = 0;
};
