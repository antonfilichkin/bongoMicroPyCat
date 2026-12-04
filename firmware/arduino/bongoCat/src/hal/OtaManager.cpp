#include "OtaManager.h"
#include "../config.h"

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include "DashboardPage.h"

namespace {
WebServer gServer(OTA_HTTP_PORT);

} // namespace

void OtaManager::begin(uint32_t nowMs) {
    if (!OTA_ENABLED) {
        active_ = false;
        return;
    }

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(OTA_SSID, OTA_PASSWORD)) {
        Serial.println(F("[OTA] SoftAP start failed; continuing without OTA"));
        active_ = false;
        return;
    }

    startMs_ = nowMs;
    active_ = true;
    uploading_ = false;

    Serial.print(F("[OTA] WiFi AP: "));
    Serial.print(OTA_SSID);
    Serial.print(F("  IP: "));
    Serial.println(WiFi.softAPIP());

    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.onStart([this]() { uploading_ = true; });
    ArduinoOTA.onEnd([this]() { uploading_ = false; });
    ArduinoOTA.onError([this](ota_error_t) { uploading_ = false; });
    ArduinoOTA.begin();

    registerRoutes();

    gServer.begin();
    Serial.println(F("[OTA] Dashboard at http://192.168.4.1/"));
}

void OtaManager::registerRoutes() {
    gServer.on("/", HTTP_GET, []() {
        gServer.send_P(200, "text/html; charset=utf-8", kDashboardHtml);
    });

    gServer.on("/api/status", HTTP_GET, [this]() {
        String json;
        json.reserve(512);
        if (api_.statusJson) {
            api_.statusJson(json);
        } else {
            json = F("{}");
        }
        gServer.sendHeader(F("Cache-Control"), F("no-store"));
        gServer.send(200, "application/json", json);
    });

    gServer.on("/api/screen", HTTP_GET, [this]() {
        const uint8_t* buf = api_.screen ? api_.screen() : nullptr;
        if (buf == nullptr) {
            gServer.send(503, "text/plain", "no screen");
            return;
        }
        gServer.sendHeader(F("Cache-Control"), F("no-store"));
        // send_P takes a length, so binary data is fine (PROGMEM is plain memory on the ESP32).
        gServer.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(buf),
                       DISPLAY_WIDTH * DISPLAY_HEIGHT / 8);
    });

    gServer.on("/api/game", HTTP_POST, [this]() {
        const long idx = gServer.hasArg("i") ? gServer.arg("i").toInt() : -1;
        const bool ok = idx >= 0 && api_.selectGame && api_.selectGame(static_cast<size_t>(idx));
        gServer.send(ok ? 200 : 400, "text/plain", ok ? "OK" : "bad game index");
    });

    gServer.on("/api/wifi/extend", HTTP_POST, [this]() {
        extend(millis());
        gServer.send(200, "text/plain", "OK");
    });

    gServer.on("/api/reboot", HTTP_POST, [this]() {
        gServer.send(200, "text/plain", "Rebooting");
        requestReboot(millis());
    });

    gServer.on(
        "/update",
        HTTP_POST,
        []() {
            const bool ok = !Update.hasError();
            gServer.send(ok ? 200 : 500, "text/plain", ok ? "OK - Rebooting" : "Update Failed");
            delay(250);
            if (ok) {
                ESP.restart();
            }
        },
        [this]() {
            HTTPUpload& upload = gServer.upload();
            if (upload.status == UPLOAD_FILE_START) {
                uploading_ = true;
                if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                    Update.printError(Serial);
                }
            } else if (upload.status == UPLOAD_FILE_WRITE) {
                if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                    Update.printError(Serial);
                }
            } else if (upload.status == UPLOAD_FILE_END) {
                if (!Update.end(true)) {
                    Update.printError(Serial);
                }
                uploading_ = false;
            } else if (upload.status == UPLOAD_FILE_ABORTED) {
                Update.abort();
                uploading_ = false;
            }
        }
    );

}

void OtaManager::handle(uint32_t nowMs) {
    if (!active_) {
        return;
    }

    ArduinoOTA.handle();
    gServer.handleClient();

    if (rebootPending_ && static_cast<int32_t>(nowMs - rebootAtMs_) >= 0) {
        if (api_.beforeReboot) {
            api_.beforeReboot();
        }
        ESP.restart();
    }

    if (OTA_AP_TIMEOUT_MS > 0 && !uploading_ && (nowMs - startMs_) >= OTA_AP_TIMEOUT_MS) {
        Serial.println(F("[OTA] AP timeout reached; disabling WiFi to save power"));
        stop();
    }
}

uint32_t OtaManager::remainingMs(uint32_t nowMs) const {
    if (!active_ || OTA_AP_TIMEOUT_MS == 0) {
        return 0;
    }
    const uint32_t elapsed = nowMs - startMs_;
    return elapsed >= OTA_AP_TIMEOUT_MS ? 0 : OTA_AP_TIMEOUT_MS - elapsed;
}

void OtaManager::stop() {
    if (!active_) {
        return;
    }
    gServer.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    active_ = false;
    uploading_ = false;
}
