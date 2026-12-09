#include <includes.h>

#include <ArduinoOTA.h>
#include <Update.h>
#include <esp_ota_ops.h>

OTAHANDLER otaHandler;

bool     OTAHANDLER::updateInProgress    = false;
uint32_t OTAHANDLER::restartRequested_MS = 0;

#define OTA_WEB_USERNAME "admin"

// Error of the current web upload, which is sent back to the browser
static String webUpdateError;

// clang-format off
static const char OTA_UPDATE_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Panel - Firmware Update</title>
<style>
body{font-family:sans-serif;background:#f4f4f4;margin:0;padding:16px;color:#222}
.card{max-width:480px;margin:0 auto;background:#fff;border-radius:6px;padding:20px;box-shadow:0 1px 4px rgba(0,0,0,.2)}
h1{font-size:1.3em;margin-top:0}
button{background:#3498db;color:#fff;border:0;border-radius:4px;padding:10px 18px;font-size:1em;cursor:pointer}
button:disabled{background:#999}
progress{width:100%;height:20px;margin-top:16px}
small{color:#666}
#msg{margin-top:12px;font-weight:bold}
a{color:#3498db}
</style></head><body><div class="card">
<h1>Firmware Update</h1>
<p>Installed version: <b>%VERSION%</b></p>
<p><small>Select <b>esp32_panel_update_app_0x10000.bin</b> (in <code>docs/firmware</code> after building)
or the <b>firmware.bin</b> (<code>.pio/build/ESP32-Panel/firmware.bin</code>).<br/>
The merged file <code>esp32_panel_latest.bin</code> for the web flash tool can not be used here.<br/>
The configuration is kept during the update.</small></p>
<input type="file" id="file" accept=".bin"><br/><br/>
<button id="btn" onclick="upload()">Upload &amp; Install</button>
<progress id="prog" value="0" max="100" hidden></progress>
<div id="msg"></div>
<p><a href="/">&larr; Back to the webinterface</a></p>
</div>
<script>
function upload(){
  var f=document.getElementById('file').files[0];
  var msg=document.getElementById('msg');
  if(!f){msg.textContent='Please select a file first.';return;}
  var btn=document.getElementById('btn'),prog=document.getElementById('prog');
  btn.disabled=true;prog.hidden=false;msg.textContent='Uploading...';
  var fd=new FormData();fd.append('firmware',f,f.name);
  var x=new XMLHttpRequest();
  x.upload.onprogress=function(e){if(e.lengthComputable){prog.value=Math.round(e.loaded*100/e.total);}};
  x.onload=function(){
    if(x.status==200){msg.style.color='green';msg.textContent='Update successful. The panel restarts now...';
      setTimeout(function(){location.href='/';},15000);}
    else{msg.style.color='red';msg.textContent='Update failed: '+x.responseText;btn.disabled=false;}
  };
  x.onerror=function(){msg.style.color='red';msg.textContent='Connection error during upload.';btn.disabled=false;};
  x.open('POST','/update');x.send(fd);
}
</script></body></html>)rawliteral";
// clang-format on

// Returns true if the request is allowed. If OTA_PASSWORD is defined, basic authentication is required
static bool otaAuthenticate(AsyncWebServerRequest *request) {
#ifdef OTA_PASSWORD
    if (!request->authenticate(OTA_WEB_USERNAME, OTA_PASSWORD)) {
        request->requestAuthentication();
        return false;
    }
#endif
    return true;
}

void OTAHANDLER::setup(AsyncWebServer *server, const char *hostname) {
    if (started) {
        return;
    }
    started = true;

    // ---------- Webinterface upload ----------
    server->on("/update", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (!otaAuthenticate(request)) {
            return;
        }
        // No template processor here, the page contains '%' characters (CSS)
        String page = FPSTR(OTA_UPDATE_PAGE);
        page.replace("%VERSION%", FIRMWARE_VERSION);
        request->send(200, "text/html", page);
    });

    server->on(
        "/update", HTTP_POST,
        // Called after the upload is finished
        [](AsyncWebServerRequest *request) {
            if (!otaAuthenticate(request)) {
                return;
            }
            if (webUpdateError.length() || Update.hasError() || !Update.isFinished()) {
                String error = webUpdateError.length() ? webUpdateError
                               : Update.hasError()     ? String(Update.errorString())
                                                       : String("Upload incomplete");
                request->send(500, "text/plain", error);
                OTAHANDLER::updateInProgress = false;
                return;
            }
            AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", "OK");
            response->addHeader("Connection", "close");
            request->send(response);
            // Restart a moment later from the loop, so the response can still be sent
            OTAHANDLER::restartRequested_MS = millis();
        },
        // Called for every received chunk of the file
        [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
#ifdef OTA_PASSWORD
            if (!request->authenticate(OTA_WEB_USERNAME, OTA_PASSWORD)) {
                return;
            }
#endif
            if (index == 0) {
                DPRINTLN("OTA: Web update started, file: " + filename);
                webUpdateError = "";
                const esp_partition_t *nextPartition = esp_ota_get_next_update_partition(NULL);
                if (nextPartition == NULL) {
                    webUpdateError = "No OTA partition available";
                    DPRINTLN("OTA: " + webUpdateError);
                    return;
                }
                // Reject files bigger than the app partition, e.g. the merged firmware image for the web flash tool
                if (request->contentLength() > nextPartition->size) {
                    webUpdateError = "File too big. Please use the firmware.bin, not the merged esp32_panel_latest.bin";
                    DPRINTLN("OTA: " + webUpdateError);
                    return;
                }
                OTAHANDLER::updateInProgress = true;
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                    DPRINTLN("OTA: " + String(Update.errorString()));
                }
            }
            if (Update.isRunning() && !Update.hasError()) {
                if (Update.write(data, len) != len) {
                    DPRINTLN("OTA: " + String(Update.errorString()));
                }
            }
            if (final && Update.isRunning()) {
                if (Update.end(true)) {
                    DPRINTLN("OTA: Web update successful, " + String(index + len) + " bytes. Restarting...");
                } else {
                    DPRINTLN("OTA: " + String(Update.errorString()));
                }
            }
        });

    // ---------- ArduinoOTA (PlatformIO / Arduino IDE network upload) ----------
    ArduinoOTA.setHostname(hostname);
    // mDNS is started by the WiFi handling in station mode (incl. the arduino OTA service), not by ArduinoOTA
    ArduinoOTA.setMdnsEnabled(false);
#ifdef OTA_PASSWORD
    ArduinoOTA.setPassword(OTA_PASSWORD);
#endif
    ArduinoOTA
        .onStart([]() {
            OTAHANDLER::updateInProgress = true;
            DPRINTLN("OTA: ArduinoOTA update started");
        })
        .onEnd([]() { DPRINTLN("OTA: ArduinoOTA update finished. Restarting..."); })
        .onError([](ota_error_t error) {
            OTAHANDLER::updateInProgress = false;
            DPRINTLN("OTA: ArduinoOTA error " + String(error));
        });
    ArduinoOTA.begin();

    DPRINTLN("OTA: Firmware update available at http://<ip>/update or via PlatformIO (env ESP32-Panel-OTA)");
}

void OTAHANDLER::loop() {
    if (!started) {
        return;
    }
    ArduinoOTA.handle();

    if (restartRequested_MS != 0 && millis() - restartRequested_MS > 1000) {
        ESP.restart();
    }
}
