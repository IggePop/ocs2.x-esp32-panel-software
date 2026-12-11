#include <includes.h>

#include <ArduinoJson.h>
#include <configExport.h>
#include <configKeys.h>

CONFIGEXPORT configExport;

uint32_t CONFIGEXPORT::restartRequested_MS = 0;

// Maximum size of an imported file - a complete export is about 2 kB
#define CONFIG_IMPORT_MAX_SIZE 8192

static const char *const inputKeyNames[]         = INPUT_KEY_NAMES;
static const char *const displayModeNames[]      = {"Default", "OCS2 only", "ColdEnd only"};
static const char *const communicationModeNames[] = {"automatic(serial first)", "only serial", "only wifi"};
static const char *const axisNames[]             = {"X", "Y", "Z"};
static const char *const xyz[]                   = {"x", "y", "z"};

static_assert(sizeof(inputKeyNames) / sizeof(inputKeyNames[0]) == 16, "INPUT_KEY_NAMES must have one name per input (16)");

// Received file of the current import request (only one import at a time)
static String importBuffer;
static bool   importTooBig = false;

// clang-format off
static const char CONFIG_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>%TITLE% - Settings Backup</title>
<link rel="stylesheet" href="/css/normalize.css"><link rel="stylesheet" href="/css/style.css"><link rel="stylesheet" href="/css/custom.css">
<style>
.container{padding-top:20px!important}
.card{max-width:560px;margin:0 auto 16px!important}
.card p{margin:0 0 12px}
.card small{color:var(--muted);font-size:1.3rem;line-height:1.5}
.card a.button{display:inline-block;background:var(--accent);color:var(--accent-text);border-radius:var(--radius-sm);padding:10px 18px;
font-weight:600;text-decoration:none}
input[type=file]{height:auto;padding:8px}
#msg{margin-top:12px;font-weight:600;white-space:pre-wrap}#msg.ok{color:var(--ok)}#msg.err{color:var(--danger)}
.back{display:inline-block;margin:0 auto;color:var(--accent);text-decoration:none;font-weight:600}
.wrap{max-width:560px;margin:0 auto}
</style></head><body>
<div><h4><div id="mainHeader">%HEADER%</div></h4></div><hr>
<div class="container">
<div class="card"><h5>Export settings</h5>
<p><small>Downloads all settings and the calibration as JSON file. The keys are the names shown below each setting.
Passwords (WiFi, hotspot, login) are <b>not</b> exported.</small></p>
<a class="button" href="/config/export">Download settings</a></div>
<div class="card"><h5>Import settings</h5>
<p><small>Uploads a settings file and restarts the panel. The file is checked completely first - if anything is
invalid, nothing is changed. Settings missing in the file (e.g. passwords) are kept.</small></p>
<input type="file" id="file" accept=".json,application/json">
<button id="btn" onclick="upload()">Import &amp; Restart</button>
<div id="msg"></div></div>
<div class="wrap"><a class="back" href="/">&larr; Back to the webinterface</a></div>
</div>
<script>
function upload(){
  var f=document.getElementById('file').files[0],msg=document.getElementById('msg'),btn=document.getElementById('btn');
  if(!f){msg.className='err';msg.textContent='Please select a file first.';return;}
  if(!confirm('Import the settings from "'+f.name+'" and restart the panel?'))return;
  btn.disabled=true;msg.className='';msg.textContent='Importing...';
  var fd=new FormData();fd.append('config',f,f.name);
  var x=new XMLHttpRequest();
  x.onload=function(){
    if(x.status==200){msg.className='ok';msg.textContent=x.responseText+'\nThe panel restarts now...';
      setTimeout(function(){location.href='/';},15000);}
    else{msg.className='err';msg.textContent='Import failed: '+(x.status==401?'login required':x.responseText);btn.disabled=false;}
  };
  x.onerror=function(){msg.className='err';msg.textContent='Connection error.';btn.disabled=false;};
  x.open('POST','/config/import');x.send(fd);
}
</script></body></html>)rawliteral";
// clang-format on

String CONFIGEXPORT::exportJson() {
    JsonDocument doc;
    doc["_format"]   = 1;
    doc["_firmware"] = FIRMWARE_VERSION;
    doc["_note"]     = "OCS2 Panel settings. Passwords are not exported.";

    for (int i = 0; i < 16; i++) {
        doc[String(KEY_INPUT_PREFIX) + inputKeyNames[i]] = allInputFunctions[mainConfig.inputs[i]];
    }
    doc[KEY_DISPLAY_MODE]                = displayModeNames[mainConfig.displayMode % 3];
    doc[KEY_COMMUNICATION_MODE]          = communicationModeNames[mainConfig.communicationMode % 3];
    doc[KEY_WIFI_DEFAULT_ON]             = mainConfig.wifiDefaultOn;
    doc[KEY_OCS2_WIRELESS_ID]            = mainConfig.ocs2MacAddressCustomByte;
    doc[KEY_WIFI_SSID]                   = mainConfig.wifiSsid;
    doc[KEY_WIFI_HOSTNAME]               = mainConfig.wifiHostname;
    doc[KEY_WEB_USERNAME]                = mainConfig.webUsername;
    doc[KEY_WEB_LOGIN_PROTECT_WEBSOCKET] = !mainConfig.webLoginSkipWebsocket;

    for (int i = 0; i < 3; i++) {
        doc[String(KEY_CAL_OFFSET_PREFIX) + xyz[i]] = calibrationConfig.joystickOffsets[i];
        doc[String(KEY_CAL_AXIS_PREFIX) + xyz[i]]   = axisNames[calibrationConfig.joystickAxes[i] % 3];
        doc[String(KEY_CAL_INVERT_PREFIX) + xyz[i]] = calibrationConfig.invertAxis[i];
    }
    doc[KEY_CAL_INVERT_FEEDRATE]     = calibrationConfig.invertFeedrate;
    doc[KEY_CAL_INVERT_ROTATION]     = calibrationConfig.invertRotationSpeed;
    doc[KEY_CAL_INVERT_COLDEND_MIST] = calibrationConfig.invertColdEndMistPoti;
    doc[KEY_CAL_INVERT_COLDEND_SPIT] = calibrationConfig.invertColdEndSpitPoti;

    String out;
    serializeJsonPretty(doc, out);
    return out;
}

// ---------- import helpers: each returns false and sets error if the value is invalid ----------

template <typename T> static int findName(const T *names, int count, const String &value) {
    for (int i = 0; i < count; i++) {
        if (value.equalsIgnoreCase(names[i])) {
            return i;
        }
    }
    return -1;
}

static bool readBool(JsonVariant v, const char *key, bool &target, String &error) {
    if (!v.is<bool>()) {
        error = String(key) + ": true or false expected";
        return false;
    }
    target = v.as<bool>();
    return true;
}

static bool readString(JsonVariant v, const char *key, char *target, size_t size, size_t minLength, String &error) {
    if (!v.is<const char *>()) {
        error = String(key) + ": text expected";
        return false;
    }
    String value = v.as<String>();
    if (value.length() >= size || (value.length() > 0 && value.length() < minLength)) {
        error = String(key) + ": length must be " + (minLength ? String(minLength) + "-" : String("max. ")) + String(size - 1) +
                " characters";
        return false;
    }
    strlcpy(target, value.c_str(), size);
    return true;
}

bool CONFIGEXPORT::importJson(const String &json, String &error, String &warnings) {
    JsonDocument         doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        error = String("not a valid JSON file (") + err.c_str() + ")";
        return false;
    }
    if (!doc.is<JsonObject>()) {
        error = "not a settings file";
        return false;
    }

    // work on copies - nothing is changed unless the whole file is valid
    CONFIGURATION      newConfig = mainConfig;
    CALIBRATION_CONFIG newCal    = calibrationConfig;
    int                applied   = 0;
    warnings                     = "";

    for (JsonPair kv : doc.as<JsonObject>()) {
        String      key = kv.key().c_str();
        JsonVariant v   = kv.value();
        bool        ok  = true;
        bool        known = true;

        if (key.startsWith("_")) {
            continue;   // meta data like _format, _firmware
        } else if (key.startsWith(KEY_INPUT_PREFIX)) {
            int input = findName(inputKeyNames, 16, key.substring(strlen(KEY_INPUT_PREFIX)));
            if (input < 0) {
                known = false;
            } else {
                int function = findName(allInputFunctions, InputFunctions::func_empty + 1, v.as<String>());
                if (!v.is<const char *>() || function < 0) {
                    error = key + ": unknown function '" + v.as<String>() + "'";
                    return false;
                }
                newConfig.inputs[input] = (InputFunctions) function;
            }
        } else if (key == KEY_DISPLAY_MODE) {
            int mode = findName(displayModeNames, 3, v.as<String>());
            if (mode < 0) {
                error = key + ": unknown value '" + v.as<String>() + "'";
                return false;
            }
            newConfig.displayMode = (DisplayMode) mode;
        } else if (key == KEY_COMMUNICATION_MODE) {
            int mode = findName(communicationModeNames, 3, v.as<String>());
            if (mode < 0) {
                error = key + ": unknown value '" + v.as<String>() + "'";
                return false;
            }
            newConfig.communicationMode = (CommunicationMode) mode;
        } else if (key == KEY_WIFI_DEFAULT_ON) {
            ok = readBool(v, KEY_WIFI_DEFAULT_ON, newConfig.wifiDefaultOn, error);
        } else if (key == KEY_OCS2_WIRELESS_ID) {
            if (!v.is<int>() || v.as<int>() < 0 || v.as<int>() > 255) {
                error = key + ": number 0-255 expected";
                return false;
            }
            newConfig.ocs2MacAddressCustomByte = v.as<int>();
        } else if (key == KEY_WIFI_SSID) {
            ok = readString(v, KEY_WIFI_SSID, newConfig.wifiSsid, sizeof(newConfig.wifiSsid), 0, error);
        } else if (key == KEY_WIFI_PASSWORD) {
            ok = readString(v, KEY_WIFI_PASSWORD, newConfig.wifiPassword, sizeof(newConfig.wifiPassword), 0, error);
        } else if (key == KEY_WIFI_HOSTNAME) {
            ok = readString(v, KEY_WIFI_HOSTNAME, newConfig.wifiHostname, sizeof(newConfig.wifiHostname), 0, error);
            for (char *c = newConfig.wifiHostname; ok && *c; c++) {
                if (!isalnum(*c) && *c != '-') {
                    *c = '-';   // same rule as in the webinterface
                }
            }
        } else if (key == KEY_HOTSPOT_PASSWORD) {
            ok = readString(v, KEY_HOTSPOT_PASSWORD, newConfig.hotspotPassword, sizeof(newConfig.hotspotPassword), 8, error);
        } else if (key == KEY_WEB_USERNAME) {
            ok = readString(v, KEY_WEB_USERNAME, newConfig.webUsername, sizeof(newConfig.webUsername), 0, error);
        } else if (key == KEY_WEB_PASSWORD) {
            ok = readString(v, KEY_WEB_PASSWORD, newConfig.webPassword, sizeof(newConfig.webPassword), 6, error);
        } else if (key == KEY_WEB_LOGIN_PROTECT_WEBSOCKET) {
            bool protect;
            ok                              = readBool(v, KEY_WEB_LOGIN_PROTECT_WEBSOCKET, protect, error);
            newConfig.webLoginSkipWebsocket = !protect;
        } else if (key == KEY_CAL_INVERT_FEEDRATE) {
            ok = readBool(v, KEY_CAL_INVERT_FEEDRATE, newCal.invertFeedrate, error);
        } else if (key == KEY_CAL_INVERT_ROTATION) {
            ok = readBool(v, KEY_CAL_INVERT_ROTATION, newCal.invertRotationSpeed, error);
        } else if (key == KEY_CAL_INVERT_COLDEND_MIST) {
            ok = readBool(v, KEY_CAL_INVERT_COLDEND_MIST, newCal.invertColdEndMistPoti, error);
        } else if (key == KEY_CAL_INVERT_COLDEND_SPIT) {
            ok = readBool(v, KEY_CAL_INVERT_COLDEND_SPIT, newCal.invertColdEndSpitPoti, error);
        } else {
            known = false;
            for (int i = 0; i < 3 && !known; i++) {
                if (key == String(KEY_CAL_OFFSET_PREFIX) + xyz[i]) {
                    known = true;
                    if (!v.is<int>() || abs(v.as<int>()) > 4095) {
                        error = key + ": number -4095..4095 expected";
                        return false;
                    }
                    newCal.joystickOffsets[i] = v.as<int>();
                } else if (key == String(KEY_CAL_AXIS_PREFIX) + xyz[i]) {
                    known    = true;
                    int axis = findName(axisNames, 3, v.as<String>());
                    if (!v.is<const char *>() || axis < 0) {
                        error = key + ": X, Y or Z expected";
                        return false;
                    }
                    newCal.joystickAxes[i] = axis;
                } else if (key == String(KEY_CAL_INVERT_PREFIX) + xyz[i]) {
                    known = true;
                    ok    = readBool(v, key.c_str(), newCal.invertAxis[i], error);
                }
            }
        }

        if (!ok) {
            return false;
        }
        if (known) {
            applied++;
        } else {
            warnings += (warnings.length() ? ", " : "") + key;
        }
    }

    if (applied == 0) {
        error = "no settings found in the file";
        return false;
    }

    mainConfig        = newConfig;
    calibrationConfig = newCal;
    CONFIGMANAGER::saveMainConfig();
    CONFIGMANAGER::saveCalibrationConfig();
    DPRINTLN("Config import: " + String(applied) + " settings imported" + (warnings.length() ? ", ignored: " + warnings : ""));
    return true;
}

void CONFIGEXPORT::setup(AsyncWebServer *server) {
    if (started) {
        return;
    }
    started = true;

    // Page, export and import are protected by the login middleware (espui_handler.cpp).
    // The subpaths have to be registered before "/config", because "/config" also matches "/config/...".
    server->on("/config/export", HTTP_GET, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(200, "application/json", CONFIGEXPORT::exportJson());
        response->addHeader("Content-Disposition", "attachment; filename=\"ocs2-panel-settings.json\"");
        request->send(response);
    });

    server->on(
        "/config/import", HTTP_POST,
        // Called after the upload is complete - the login middleware has run before
        [](AsyncWebServerRequest *request) {
            if (importTooBig) {
                importBuffer = String();
                request->send(400, "text/plain", "File too big");
                return;
            }
            String error, warnings;
            bool   ok = CONFIGEXPORT::importJson(importBuffer, error, warnings);
            importBuffer = String();
            if (!ok) {
                request->send(400, "text/plain", error);
                return;
            }
            String text = "Settings imported.";
            if (warnings.length()) {
                text += " Ignored unknown keys: " + warnings;
            }
            request->send(200, "text/plain", text);
            CONFIGEXPORT::restartRequested_MS = millis();
        },
        // Called for every received chunk. Upload data is processed BEFORE the login middleware runs, so check the
        // login here as well (otherwise unauthenticated uploads could at least fill the memory).
        [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
            if (!isWebRequestAuthorized(request)) {
                return;
            }
            if (index == 0) {
                importBuffer = String();
                importTooBig = false;
            }
            if (importTooBig || index + len > CONFIG_IMPORT_MAX_SIZE) {
                importTooBig = true;
                return;
            }
            importBuffer.concat((const char *) data, len);
        });

    server->on("/config", HTTP_GET, [](AsyncWebServerRequest *request) {
        String page = FPSTR(CONFIG_PAGE);
        page.replace("%HEADER%", webHeaderTitle());
        page.replace("%TITLE%", webHeaderText());
        request->send(200, "text/html", page);
    });
}

void CONFIGEXPORT::loop() {
    if (restartRequested_MS != 0 && millis() - restartRequested_MS > 1000) {
        ESP.restart();
    }
}
