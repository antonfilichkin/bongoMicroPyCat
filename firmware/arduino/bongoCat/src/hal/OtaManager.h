#pragma once
#include <Arduino.h>

class OtaManager {
public:
    void begin(uint32_t nowMs);
    void handle(uint32_t nowMs);
    void stop();

    bool isActive() const { return active_; }
    bool isUploading() const { return uploading_; }
    // ms until the AP shuts down (0 if inactive or no timeout configured).
    uint32_t remainingMs(uint32_t nowMs) const;

private:
    bool active_ = false;
    bool uploading_ = false;
    uint32_t startMs_ = 0;
};
