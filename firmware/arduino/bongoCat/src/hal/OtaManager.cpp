#include "OtaManager.h"
#include "../config.h"

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoOTA.h>

namespace {
WebServer gServer(OTA_HTTP_PORT);

const char kUploadHtml[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>BongoCat OTA</title>
  <style>
    body{font-family:sans-serif;max-width:420px;margin:2rem auto;padding:0 1rem;background:#111;color:#eee}
    button,input{width:100%;margin:.6rem 0;padding:.7rem;box-sizing:border-box;border-radius:8px;border:1px solid #444}
    button{background:#3b82f6;color:#fff;border:none;font-weight:bold;cursor:pointer}
  </style>
</head>
<body>
  <h2>BongoCat Firmware Update</h2>
  <p>Select compiled <code>.bin</code> firmware to flash over WiFi:</p>
  <form method="POST" action="/update" enctype="multipart/form-data">
    <input type="file" name="firmware" accept=".bin" required>
    <button type="submit">Upload &amp; Reboot</button>
  </form>
</body>
</html>
)HTML";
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

    gServer.on("/", HTTP_GET, []() {
        gServer.send_P(200, "text/html", kUploadHtml);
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

    gServer.begin();
    Serial.println(F("[OTA] Web updater ready at http://192.168.4.1/"));
}

void OtaManager::handle(uint32_t nowMs) {
    if (!active_) {
        return;
    }

    ArduinoOTA.handle();
    gServer.handleClient();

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
