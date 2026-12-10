#pragma once

#include <ESPAsyncWebServer.h>

// Normally set as build flag in platformio.ini
#ifndef FIRMWARE_VERSION
    #define FIRMWARE_VERSION "unknown"
#endif

// Over-the-air firmware updates
// - Webinterface: http://<ip of the panel>/ota -> upload the firmware.bin
// - PlatformIO: pio run -e ESP32-Panel-OTA -t upload (uploads to /ota with curl)
class OTAHANDLER {
  public:
    // Has to be called after the WiFi and the webserver have been started
    void setup(AsyncWebServer *server, const char *hostname);
    // Has to be called periodically
    void loop();

    static bool updateInProgress;

  private:
    bool            started             = false;
    static uint32_t restartRequested_MS;
};

extern OTAHANDLER otaHandler;
