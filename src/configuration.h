#pragma once

// This mac address has to match the mac address of the ESP32 on the ColdEnd32
#define COLDEND_MAC_ADDRESS                                                                                                                \
    { 0x5E, 0x0, 0x0, 0x0, 0x0, 0x5 }

#define USE_WIFI_WEBINTERFACE   // Comment this line to disable the webinterface
// #define FORCE_WIFI_DEFAULT_ON   // Uncomment this line to force the webinterface to be always on, useful if it has been deactivated in
// the config and the menu button on the pcb does not work

// Time in ms the panel tries to connect to the configured WiFi network (station mode).
// If no connection can be established in this time, the panel starts its own hotspot as fallback,
// so the webinterface stays reachable, e.g. to fix wrong credentials.
#define WIFI_STATION_CONNECT_TIMEOUT_MS 20000
// While the fallback hotspot is active, the panel retries to connect to the WiFi network in this interval - but only
// while nobody is connected to the hotspot, because every attempt disturbs the hotspot (the radio has to change channels).
#define WIFI_STATION_RETRY_INTERVAL_MS 60000
// Time in ms a single reconnect attempt may take while the fallback hotspot is active
#define WIFI_STATION_RETRY_TIMEOUT_MS 15000

// Over-the-air updates (webinterface http://<ip>/update and PlatformIO env ESP32-Panel-OTA).
// Only available while the webinterface/WiFi is running.
#define USE_OTA_UPDATE   // Comment this line to disable OTA updates
// Uncomment to protect OTA updates with a password (webinterface user: admin). Also set it as upload_flags in platformio.ini
// #define OTA_PASSWORD "change-me"

// Passwords for the hotspot and the login of the webinterface are configured in the webinterface ("Security").
// Forgotten password: hold the menu button on the PCB while powering on the panel - then hotspot and webinterface
// run without passwords for this session and new passwords can be set.

// Time in ms we wait between sending measured inputs over WiFi
// Typical values for different purposes:
// - Control inputs like joystick or potentiometer: 50ms
// - Only use display for information like temperatur or Autosquare state: 500ms
// - Typical value for the coldend delay: 100ms
#define OCS2_WIFI_DELAY    50
#define COLDEND_WIFI_DELAY 100

// If the OCS2/ColdEnd32 does not answer ESP-NOW messages (e.g. switched off or on another WiFi channel), the panel only sends
// a probe message in this interval instead of the normal rate. Every unanswered message is repeated several times by the
// radio at the lowest data rate - at full rate this blocks the radio and the webinterface/WiFi stop working.
#define ESPNOW_OFFLINE_FAILED_THRESHOLD 20
#define ESPNOW_OFFLINE_PROBE_INTERVAL_MS 1000

// Time in ms we wait between sending measured inputs over Serial
// Typical values for different purposes:
// - Control inputs like joystick or potentiometer: 50ms
// - Only use display for information like temperatur or Autosquare state: 500ms
#define OCS2_SERIAL_DELAY 50

// Uncomment to enable debug messages over serial communication(usb)
#define OCS_DEBUG