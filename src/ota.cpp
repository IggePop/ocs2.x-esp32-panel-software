#include <includes.h>

#include <Update.h>
#include <esp_ota_ops.h>

OTAHANDLER otaHandler;

bool     OTAHANDLER::updateInProgress    = false;
uint32_t OTAHANDLER::restartRequested_MS = 0;


// Error of the current web upload, which is sent back to the browser
static String webUpdateError;

// clang-format off
static const char OTA_UPDATE_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>%TITLE% - Firmware Update</title>
<!-- same stylesheets as the webinterface, so the page follows its design (light/dark mode, colors, buttons) -->
<link rel="stylesheet" href="/css/normalize.css"><link rel="stylesheet" href="/css/style.css"><link rel="stylesheet" href="/css/custom.css">
<style>
.container{padding-top:20px!important}
.card{max-width:560px;margin:0 auto!important}
.card p{margin:0 0 12px}
.card small{color:var(--muted);font-size:1.3rem;line-height:1.5}
input[type=file]{height:auto;padding:8px}
progress{width:100%;height:10px;margin:12px 0 0;accent-color:var(--accent)}
#msg{margin-top:12px;font-weight:600}#msg.ok{color:var(--ok)}#msg.err{color:var(--danger)}
.back{display:inline-block;margin-top:16px;color:var(--accent);text-decoration:none;font-weight:600}
</style></head><body>
<div><h4><div id="mainHeader">%HEADER%</div></h4></div><hr>
<div class="container"><div class="card">
<h5>Firmware Update</h5>
<p>Installed version: <b>%VERSION%</b></p>
<p><small>Select <b>esp32_panel_update_app_0x10000.bin</b> (in <code>docs/firmware</code> after building)
or the <b>firmware.bin</b> (<code>.pio/build/ESP32-Panel/firmware.bin</code>).<br/>
The merged file <code>esp32_panel_latest.bin</code> for the web flash tool can not be used here.<br/>
The configuration is kept during the update.</small></p>
<input type="file" id="file" accept=".bin">
<button id="btn" onclick="upload()">Upload &amp; Install</button>
<progress id="prog" value="0" max="100" hidden></progress>
<div id="msg"></div>
<a class="back" href="/">&larr; Back to the webinterface</a>
</div></div>
<script>
function upload(){
  var f=document.getElementById('file').files[0];
  var msg=document.getElementById('msg');
  if(!f){msg.className='err';msg.textContent='Please select a file first.';return;}
  var btn=document.getElementById('btn'),prog=document.getElementById('prog');
  btn.disabled=true;prog.hidden=false;msg.className='';msg.textContent='Uploading...';
  var fd=new FormData();fd.append('firmware',f,f.name);
  var x=new XMLHttpRequest();
  x.upload.onprogress=function(e){if(e.lengthComputable){prog.value=Math.round(e.loaded*100/e.total);}};
  x.onload=function(){
    if(x.status==200){msg.className='ok';msg.textContent='Update successful. The panel restarts now...';
      setTimeout(function(){location.href='/';},15000);}
    else{msg.className='err';msg.textContent='Update failed: '+(x.status==401?'login required':x.responseText);btn.disabled=false;}
  };
  x.onerror=function(){msg.className='err';msg.textContent='Connection error during upload.';btn.disabled=false;};
  x.open('POST','/ota');x.send(fd);
}
</script></body></html>)rawliteral";
// clang-format on

void OTAHANDLER::setup(AsyncWebServer *server, const char *hostname) {
    if (started) {
        return;
    }
    started = true;

    // ---------- Webinterface upload ----------
    // Protected by the login of the webinterface (middleware in espui_handler.cpp)
    server->on("/ota", HTTP_GET, [](AsyncWebServerRequest *request) {
        // No template processor here, the page contains '%' characters (CSS)
        String page = FPSTR(OTA_UPDATE_PAGE);
        page.replace("%VERSION%", FIRMWARE_VERSION);
        page.replace("%HEADER%", webHeaderTitle());
        page.replace("%TITLE%", webHeaderText());
        request->send(200, "text/html", page);
    });

    server->on(
        "/ota", HTTP_POST,
        // Called after the upload is finished (the middleware already rejected requests without login)
        [](AsyncWebServerRequest *request) {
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
            // The upload data is processed while it is received - BEFORE the login middleware runs (it runs when the
            // request is complete). So check the login here, otherwise firmware could be written without login.
            if (!isWebRequestAuthorized(request)) {
                if (index == 0) {
                    DPRINTLN("OTA: upload without valid login rejected");
                }
                return;
            }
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

    (void) hostname;

    DPRINTLN("OTA: Firmware update available at http://<ip>/ota");
}

void OTAHANDLER::loop() {
    if (!started) {
        return;
    }

    if (restartRequested_MS != 0 && millis() - restartRequested_MS > 1000) {
        ESP.restart();
    }
}
