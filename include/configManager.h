#pragma once

#include <display.h>
#include <ioConfig.h>

typedef struct {
    int     joystickOffsets[3];
    uint8_t joystickAxes[3];   // 0 = X, 1 = Y, 2 = Z -> used to remap the axes, if they are connected to the wrong pin
    bool    invertAxis[3];
    bool    invertFeedrate;
    bool    invertRotationSpeed;
    bool    invertColdEndMistPoti;
    bool    invertColdEndSpitPoti;
} CALIBRATION_CONFIG;

enum CommunicationMode {
    automatic,
    onlySerial,
    onlyWifi,
};

// Configuration for the inputs
// There are 17 inputs which can be mapped to functions
// Example: inputs[0](Inputs::in_joystickX) mapped to InputFunctions::func_ok that means,
// the input joystickX is mapped to the function ok
typedef struct {
    InputFunctions    inputs[16];
    DisplayMode       displayMode;
    bool              wifiDefaultOn;
    CommunicationMode communicationMode;
    uint8_t           ocs2MacAddressCustomByte;   // Wireless Address of the OCS2
    // WiFi station settings - new fields must stay at the end of the struct, so older saved configs can still be loaded
    char wifiSsid[33];       // SSID of the WiFi network to connect to. Empty = start own hotspot
    char wifiPassword[65];   // Password of the WiFi network
    char wifiHostname[33];   // Hostname used for DHCP and mDNS. Empty = default hostname
    // Security settings (configured in the webinterface)
    char hotspotPassword[64];   // WPA2 password of the hotspot, 8-63 characters. Empty = open hotspot
    char webUsername[33];       // Login user of the webinterface. Empty = "admin"
    char webPassword[65];       // Login password of the webinterface. Empty = no login
    bool webLoginSkipWebsocket; // true = the websocket is not protected (for browsers that do not send the login)
} CONFIGURATION;

extern CALIBRATION_CONFIG calibrationConfig;
extern CONFIGURATION      mainConfig;

class CONFIGMANAGER {
  public:
    // This is used to start the config hotspot, if there is no config is not saved in the memory
    static bool startConfigHotspot;
    // Menu button held while powering on: hotspot and webinterface without passwords for this session
    static bool securityRecovery;

    void setup();

    static void loadCalibrationConfig();
    static void saveCalibrationConfig();
    static void resetCalibrationConfig();
    static void printCalibrationConfig();

    static void startHotspotAfterReset();
    static void loadHotspotConfig();

    static void loadMainConfig();
    static void saveMainConfig();
    static void resetMainConfig();
    static void printMainConfig();

  private:
};

extern CONFIGMANAGER configManager;
