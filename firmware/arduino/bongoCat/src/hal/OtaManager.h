#pragma once
#include <Arduino.h>
#include <functional>

// Hooks the web dashboard calls into the main sketch. Set them before begin().
struct DashboardApi {
    std::function<void(String&)> statusJson;  // fill with the /api/status JSON object
    std::function<const uint8_t*()> screen;   // OLED frame buffer, DISPLAY_WIDTH * DISPLAY_HEIGHT / 8 bytes
    std::function<bool(size_t)> selectGame;   // switch to game index; false if out of range
    std::function<void()> beforeReboot;       // e.g. show "Rebooting..." on the OLED
};

class OtaManager {
public:
    void setDashboard(const DashboardApi& api) { api_ = api; }
    void begin(uint32_t nowMs);
    void handle(uint32_t nowMs);
    void stop();
    // Restart the AP timeout window from now (the dashboard's "keep WiFi on").
    void extend(uint32_t nowMs) { startMs_ = nowMs; }
    // Reboot after the current HTTP response has gone out.
    void requestReboot(uint32_t nowMs) { rebootAtMs_ = nowMs + 300; rebootPending_ = true; }

    bool isActive() const { return active_; }
    bool isUploading() const { return uploading_; }
    // ms until the AP shuts down (0 if inactive or no timeout configured).
    uint32_t remainingMs(uint32_t nowMs) const;

private:
    void registerRoutes();

    DashboardApi api_;
    bool active_ = false;
    bool uploading_ = false;
    bool rebootPending_ = false;
    uint32_t rebootAtMs_ = 0;
    uint32_t startMs_ = 0;
};
