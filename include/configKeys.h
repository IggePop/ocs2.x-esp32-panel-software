#pragma once

// Names of the settings. They are shown in the webinterface below each setting (fixed width font) and are the
// keys of the configuration file (export/import on the page /config). Do not rename them - exported files use them.

// Input mapping: "input_" + name, in the order of the Inputs enum (ioConfig.h)
#define KEY_INPUT_PREFIX "input_"
#define INPUT_KEY_NAMES                                                                                                                    \
    {"joystick_x",     "joystick_y",     "joystick_z",     "feedrate",  "rotation_speed", "ok_button", "autosquare_button",              \
     "motor_start_button", "program_start_button", "axis_x_select", "axis_y_select", "axis_z_select", "button_1",  "button_2",             \
     "button_3",       "button_4"}

#define KEY_DISPLAY_MODE                "display_mode"
#define KEY_COMMUNICATION_MODE          "communication_mode"
#define KEY_WIFI_DEFAULT_ON             "wifi_default_on"
#define KEY_OCS2_WIRELESS_ID            "ocs2_wireless_id"
#define KEY_WIFI_SSID                   "wifi_ssid"
#define KEY_WIFI_PASSWORD               "wifi_password"     // not exported
#define KEY_WIFI_HOSTNAME               "wifi_hostname"
#define KEY_HOTSPOT_PASSWORD            "hotspot_password"  // not exported
#define KEY_WEB_USERNAME                "web_username"
#define KEY_WEB_PASSWORD                "web_password"      // not exported
#define KEY_WEB_LOGIN_PROTECT_WEBSOCKET "web_login_protect_websocket"

// Calibration ("calibration_" + ...)
#define KEY_CAL_OFFSET_PREFIX       "calibration_offset_"   // + x/y/z
#define KEY_CAL_AXIS_PREFIX         "calibration_axis_"     // + x/y/z, value "X"/"Y"/"Z"
#define KEY_CAL_INVERT_PREFIX       "calibration_invert_"   // + x/y/z
#define KEY_CAL_INVERT_FEEDRATE     "calibration_invert_feedrate"
#define KEY_CAL_INVERT_ROTATION     "calibration_invert_rotation_speed"
#define KEY_CAL_INVERT_COLDEND_MIST "calibration_invert_coldend_mist"
#define KEY_CAL_INVERT_COLDEND_SPIT "calibration_invert_coldend_spit"

// Label of a setting in the webinterface with its key below (ESPUI inserts the label as HTML)
#define SETTING_LABEL(text, key) text "<code>" key "</code>"
