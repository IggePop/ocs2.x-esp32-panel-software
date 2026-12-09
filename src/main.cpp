#include <includes.h>

void setup() {
    Serial.begin(115200);
    // WiFi diagnostics first, so the reset reason and all WiFi events are logged
    wifiDiag.setup();
    WIFIDIAG::memMark("start");

    // start config manager first - this loads all configuration
    configManager.setup();
    WIFIDIAG::memMark("after configManager");
    protocol.setup();
    WIFIDIAG::memMark("after protocol (ESP-NOW)");
    ioControl.setup();
    WIFIDIAG::memMark("after ioControl (GPIOs)");
    display.setup();
    WIFIDIAG::memMark("after display");
#ifdef USE_WIFI_WEBINTERFACE
    #ifdef FORCE_WIFI_DEFAULT_ON
    uiHandler.setup();
    #else
    if (mainConfig.wifiDefaultOn) {
        uiHandler.setup();
    }
    #endif
#endif
}

void loop() {}