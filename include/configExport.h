#pragma once

#include <ESPAsyncWebServer.h>

// Settings backup: page /config with export (download of a JSON file) and import (upload of that file).
// The keys are defined in configKeys.h and are also shown in the webinterface below each setting.
// Passwords are not exported. Import: all or nothing - the file is checked completely before anything is changed.
class CONFIGEXPORT {
  public:
    // Has to be called after the webserver has been started
    void setup(AsyncWebServer *server);
    // Has to be called periodically (restart after a successful import)
    void loop();

    // JSON text of the current configuration (without passwords)
    static String exportJson();
    // Checks and applies a JSON configuration. Returns false and an error text if the file is invalid
    // (nothing is changed then). warnings lists ignored keys.
    static bool importJson(const String &json, String &error, String &warnings);

  private:
    bool            started = false;
    static uint32_t restartRequested_MS;
};

extern CONFIGEXPORT configExport;
