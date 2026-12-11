#pragma once

#include <WiFi.h>

class AsyncWebServerRequest;
// true if no login is active or the request has valid login data. Used by the webserver middleware and by the
// firmware upload (/ota), which must check the login itself: upload data is processed before middlewares run.
bool isWebRequestAuthorized(AsyncWebServerRequest *request);
// Title bar of the web pages: "OCS2 Panel · <hostname>" (HTML, hostname as it was at start)
const char *webHeaderTitle();
// The same as plain text (browser tab title)
const char *webHeaderText();

class UIHANDLER {
  public:
    void setup();
    void updateStatusUI();

  private:
    void         updateButtonStyleHelper(bool enabled, bool active, uint16_t *uiHandle);
    void         updateSliderHelper(bool enabled, uint16_t value, uint16_t *uiHandle);
    void         startWiFi();
    void         startHotspot();
    void         handleWiFi();
    bool         setupDone             = false;
    bool         hotspotActive         = false;
    bool         stationMode           = false;
    bool         mdnsStarted           = false;
    uint32_t     wifiConnectStart_MS   = 0;
    uint32_t     stationRetryStart_MS  = 0;   // != 0 while a reconnect attempt runs during fallback hotspot
    uint32_t     lastStationRetry_MS   = 0;
    uint32_t     lastUiUpdate_MS = 0;
    static void  loopTask(void *pvParameters);
    TaskHandle_t loopTaskHandle;
};

extern UIHANDLER uiHandler;
