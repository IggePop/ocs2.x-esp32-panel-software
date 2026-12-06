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
    // Menu button held while powering on -> no passwords for this session (recovery if a password is forgotten)
    CONFIGMANAGER::securityRecovery = digitalRead(MENU_BUTTON_PIN) == HIGH;
    if (CONFIGMANAGER::securityRecovery) {
        DPRINTLN("Menu button pressed while starting: hotspot and webinterface WITHOUT passwords for this session.");
    }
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