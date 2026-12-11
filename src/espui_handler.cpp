#include <includes.h>
#include "webui_style.h"
#include <configExport.h>
#include <configKeys.h>

// Preferences espui_preferences;

const char *hostname = "OCS2-Panel";

// Ui handles
uint16_t uiHandles[16], displayMode, communicationMode;
// Analog inputs
uint16_t firstElement, sliderXAxis, sliderYAxis, sliderZAxis, sliderFeedrate, sliderRotationSpeed, sliderColdEndMist, sliderColdEndSpit;
// Tabs
uint16_t editConfigurationTab, showConfigurationTab, statusTab, calibrationTab;
// status elements
uint16_t statusWiFi, statusOCS2, statusColdEnd, statusInputMapping, statusCalibrationConfig, statusOCS2Data, statusColdEndData;
// Buttons
uint16_t firstButton, okButton, autosquareButton, motorStartButton, programmStartButton, axisXSelectButton, axisYSelectButton,
    axisZSelectButton, enaButton, speed1Button, speed2Button, output1Button, output2Button, output3Button, output4Button, coldEndMistButton,
    coldEndAirButton, coldEndFastButton;

String emeraldColor  = "background-color: #2FCC71;";
String alizarinColor = "background-color: #E74C3C;";

static String axeMapping[]               = {"X", "Y", "Z"};
static String invertAxisMapping[]        = {"no", "yes"};
static String autosquareStateMapping[]   = {"unknown", "squared", "finished", "not active"};
static String displayModeMapping[]       = {"Default", "OCS2 only", "ColdEnd only"};
static String communicationModeMapping[] = {"automatic(serial first)", "only serial", "only wifi"};

void emptyCallback(Control *sender, int type) {
    Serial.print("CB: id(");
    Serial.print(sender->id);
    Serial.print(") Type(");
    Serial.print(type);
    Serial.print(") '");
    Serial.print(sender->label);
    Serial.print("' = ");
    Serial.println(sender->value);
}

void displayModeCallback(Control *sender, int type) {
    // map value to a function
    byte displayModeIndex = 99;
    for (byte i = 0; i < 3; i++) {
        if (sender->value == displayModeMapping[i]) {
            displayModeIndex = i;
            break;
        }
    }
    mainConfig.displayMode = (DisplayMode) displayModeIndex;
}

void communicationModeCallback(Control *sender, int type) {
    // map value to a function
    byte index = 99;
    for (byte i = 0; i < 3; i++) {
        if (sender->value == communicationModeMapping[i]) {
            index = i;
            break;
        }
    }
    mainConfig.communicationMode = (CommunicationMode) index;
}

void wifiModeCallback(Control *sender, int type) { mainConfig.wifiDefaultOn = sender->value == "1" ? true : false; }

void saveAndRestartCallback(Control *sender, int type) {
    // Only react on releasing the button: the browser sends the value of a text field when it loses the focus, which
    // happens after the button was pressed (B_DOWN). Otherwise the last edited field would not be saved.
    if (type != B_UP) {
        return;
    }
    configManager.saveMainConfig();
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
    ESP.restart();
}

void resetAndRestartCallback(Control *sender, int type) {
    if (type != B_UP) {
        return;
    }
    configManager.resetMainConfig();
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
    ESP.restart();
}

void startCalibrationCallback(Control *sender, int type) { ioControl.startCalibration(); }

// The options of the input mapping selects have the index of the function in allInputFunctions as value (e.g. "7")
// instead of the function name. Short values are stored inside the String object (no extra heap), the displayed
// label still is the function name. Saves ~11 kB RAM for the ~270 options.
static String functionValue(const String &functionName) {
    const size_t count = sizeof(allInputFunctions) / sizeof(allInputFunctions[0]);
    for (size_t i = 0; i < count; i++) {
        if (allInputFunctions[i] == functionName) {
            return String(i);
        }
    }
    return String(InputFunctions::func_empty);
}

void extendedCallback(Control *sender, int type, void *param) {
    // map value (function index) to a function
    const long count         = sizeof(allInputFunctions) / sizeof(allInputFunctions[0]);
    long       functionIndex = sender->value.toInt();
    if (functionIndex < 0 || functionIndex >= count || (functionIndex == 0 && sender->value != "0")) {
        DPRINTLN("Invalid input function value: " + sender->value);
        return;
    }
    mainConfig.inputs[(int) param] = (InputFunctions) functionIndex;
}

const byte DNS_PORT = 53;
IPAddress  apIP(192, 168, 4, 1);
DNSServer  dnsServer;

const char *getWiFiHostname() { return mainConfig.wifiHostname[0] ? mainConfig.wifiHostname : hostname; }

// Title bar of all web pages, like the mainboard webinterface. Set once at start, so it shows the hostname in use
// (a changed hostname is only used after Save & Restart). The hostname only contains [A-Za-z0-9-], no HTML escaping needed.
static char headerTitle[80] = "OCS2 Panel";
static char headerText[64]  = "OCS2 Panel";
const char *webHeaderTitle() { return headerTitle; }
const char *webHeaderText() { return headerText; }

// Applies the hostname to the station interface. WiFi.setHostname() alone is not enough: it is only applied when the
// WiFi interface starts, but the interface was already started by ESP-NOW (protocol.setup) before.
void applyStationHostname() {
    WiFi.setHostname(getWiFiHostname());
    esp_netif_t *staNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (staNetif == NULL || esp_netif_set_hostname(staNetif, getWiFiHostname()) != ESP_OK) {
        DPRINTLN("Could not set the hostname " + String(getWiFiHostname()));
    }
}

// Hostnames may only contain letters, digits and '-' (RFC 1123), other characters are replaced by '-'
void copyHostnameToConfig(const String &value) {
    String hostnameValue = value;
    hostnameValue.trim();
    for (unsigned int i = 0; i < hostnameValue.length(); i++) {
        char c = hostnameValue[i];
        if (!isalnum(c) && c != '-') {
            hostnameValue.setCharAt(i, '-');
        }
    }
    strncpy(mainConfig.wifiHostname, hostnameValue.c_str(), sizeof(mainConfig.wifiHostname) - 1);
    mainConfig.wifiHostname[sizeof(mainConfig.wifiHostname) - 1] = '\0';
}

// Copies a text input value into a fixed size config string
void copyToConfigString(char *target, size_t size, const String &value) {
    strncpy(target, value.c_str(), size - 1);
    target[size - 1] = '\0';
}

// Login data used by the webserver. Copied once when the webinterface starts, so changes in the webinterface only
// become active after "Save & Restart" - otherwise typing a password without saving would lock out the user.
static char activeWebUsername[sizeof(CONFIGURATION::webUsername)];
static char activeWebPassword[sizeof(CONFIGURATION::webPassword)];
static bool activeWebLoginSkipWebsocket = false;

bool isWebRequestAuthorized(AsyncWebServerRequest *request) {
    return activeWebPassword[0] == '\0' || request->authenticate(activeWebUsername, activeWebPassword);
}

static const char *webLoginUsername() { return mainConfig.webUsername[0] ? mainConfig.webUsername : "admin"; }

static uint16_t securityStatusLabel;

static String securityStatusText() {
    String t;
    if (CONFIGMANAGER::securityRecovery) {
        t += "<b>Recovery mode</b> (menu button held while starting): no passwords active in this session.<br/>";
    }
    t += String("Hotspot: ") + (mainConfig.hotspotPassword[0] ? "password set" : "open") + "<br/>";
    t += String("Login: ") + (mainConfig.webPassword[0] ? String("active, user '") + webLoginUsername() + "'" : String("off"));
    if (mainConfig.webPassword[0]) {
        t += mainConfig.webLoginSkipWebsocket ? " (websocket not protected)" : " (incl. websocket)";
    }
    t += "<br/><small>Changes are active after Save &amp; Restart.</small>";
    return t;
}

void UIHANDLER::startHotspot() {
    if (hotspotActive) {
        return;
    }
    WiFi.mode(WIFI_AP_STA);
    Serial.print("Creating hotspot");
    delay(100);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    uint32_t chipId = 0;
    for (int i = 0; i < 17; i = i + 8) {
        chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
    }
    char ssid[30];
    snprintf(ssid, sizeof(ssid), "ESP32-Panel-%06X", chipId);
    size_t hotspotPasswordLength = strlen(mainConfig.hotspotPassword);
    bool   useHotspotPassword    = !CONFIGMANAGER::securityRecovery && hotspotPasswordLength >= 8 && hotspotPasswordLength <= 63;
    WiFi.softAP(ssid, useHotspotPassword ? mainConfig.hotspotPassword : NULL, 1);
    DPRINTLN(String("Hotspot ") + (useHotspotPassword ? "protected by password" : "open (no password)"));

    dnsServer.start(DNS_PORT, "*", apIP);
    hotspotActive = true;

    DPRINTLN("Use your phone or computer to connect to the Wi-Fi network " + String(ssid));
    DPRINTLN("Then open http://" + WiFi.softAPIP().toString() + " in your browser");
    DPRINTLN("Go to the configuration tab, adjust to your needs and click on save&restart");
    DPRINTLN("----------------------------------------");
}

void UIHANDLER::startWiFi() {
    if (mainConfig.wifiSsid[0] == '\0') {
        // No WiFi network configured -> use the own hotspot like before
        WiFi.setHostname(getWiFiHostname());
        startHotspot();
        return;
    }

    // Connect to the configured WiFi network. ESP-NOW keeps working in station mode, but it uses the channel
    // of the WiFi network then - so the OCS2 and ColdEnd32 have to be on the same channel (e.g. same network).
    stationMode = true;
    WiFi.mode(WIFI_STA);
    // Has to be set before WiFi.begin(), the hostname is sent to the router with the DHCP request
    applyStationHostname();
    WiFi.setAutoReconnect(true);
    // Disable modem sleep, otherwise ESP-NOW messages get delayed/lost while connected to an access point
    WiFi.setSleep(false);
    WiFi.begin(mainConfig.wifiSsid, mainConfig.wifiPassword);
    wifiConnectStart_MS = millis();
    DPRINTLN("Connecting to WiFi network " + String(mainConfig.wifiSsid) + " ...");
}

// Called periodically from the loop task
void UIHANDLER::handleWiFi() {
    if (hotspotActive) {
        dnsServer.processNextRequest();
    }
    if (!stationMode) {
        return;
    }

    if (WiFi.status() == WL_CONNECTED) {
        // Restart the timeout while connected, so the fallback hotspot only starts after a longer connection loss
        wifiConnectStart_MS = millis();
        if (!mdnsStarted) {
            DPRINTLN("Connected to WiFi network " + String(mainConfig.wifiSsid) + " on channel " + String(WiFi.channel()));
            DPRINTLN("Open http://" + WiFi.localIP().toString() + " or http://" + String(getWiFiHostname()) +
                     ".local in your browser");
            if (MDNS.begin(getWiFiHostname())) {
                MDNS.addService("http", "tcp", 80);
                DPRINTLN("mDNS responder started");
            }
            mdnsStarted = true;
        }
        // The network became reachable after the fallback hotspot was started -> hotspot is not needed anymore
        if (hotspotActive) {
            DPRINTLN("Connected to WiFi network, stopping fallback hotspot.");
            dnsServer.stop();
            WiFi.softAPdisconnect(true);
            WiFi.mode(WIFI_STA);
            WiFi.setAutoReconnect(true);
            hotspotActive        = false;
            stationRetryStart_MS = 0;
        }
        return;
    }

    // Fallback: start the own hotspot if the WiFi network can not be reached, so the webinterface stays reachable
    if (!hotspotActive) {
        if (millis() - wifiConnectStart_MS > WIFI_STATION_CONNECT_TIMEOUT_MS) {
            DPRINTLN("Could not connect to WiFi network " + String(mainConfig.wifiSsid) + ". Starting hotspot as fallback.");
            // Stop the permanent reconnect attempts. Every attempt scans all channels and the hotspot uses the same radio,
            // so clients of the hotspot lose the connection (e.g. with a wrong password the attempts never stop).
            WiFi.setAutoReconnect(false);
            WiFi.disconnect();
            startHotspot();
            lastStationRetry_MS = millis();
            DPRINTLN("The panel retries to connect every " + String(WIFI_STATION_RETRY_INTERVAL_MS / 1000) +
                     " seconds while nobody is connected to the hotspot.");
        }
        return;
    }

    // Fallback hotspot is active: retry the WiFi network from time to time, but never while somebody uses the hotspot
    bool hotspotInUse = WiFi.softAPgetStationNum() > 0;
    if (stationRetryStart_MS != 0) {
        if (hotspotInUse || millis() - stationRetryStart_MS > WIFI_STATION_RETRY_TIMEOUT_MS) {
            WiFi.disconnect();
            stationRetryStart_MS = 0;
            lastStationRetry_MS  = millis();
        }
    } else if (!hotspotInUse && millis() - lastStationRetry_MS > WIFI_STATION_RETRY_INTERVAL_MS) {
        DPRINTLN("Retrying to connect to WiFi network " + String(mainConfig.wifiSsid) + " ...");
        WiFi.begin(mainConfig.wifiSsid, mainConfig.wifiPassword);
        stationRetryStart_MS = millis();
    }
}

void UIHANDLER::setup() {
    if (setupDone) {
        return;
    }
    setupDone = true;
    // ESPUI.setVerbosity(Verbosity::VerboseJSON);
    startWiFi();
    WIFIDIAG::memMark("after WiFi start");

    statusTab = ESPUI.addControl(Tab, "", "Status");

    // WiFi connection status
    statusWiFi = ESPUI.addControl(Label, "WiFi", "-", Dark, statusTab);

    // OCS2 connection status and information if connected
    statusOCS2     = ESPUI.addControl(Label, "OCS2 connection", "unconnected", Dark, statusTab);
    statusOCS2Data = ESPUI.addControl(Label, "OCS2 Data", "empty", Dark, statusTab);
    ESPUI.updateVisibility(statusOCS2Data, false);

    // ColdEnd connection status and information if connected
    statusColdEnd     = ESPUI.addControl(Label, "ColdEnd32 connection", "unconnected", Dark, statusTab);
    statusColdEndData = ESPUI.addControl(Label, "ColdEnd Data", "empty", Dark, statusTab);
    ESPUI.updateVisibility(statusColdEndData, false);

    // Analog inputs
    String clearLabelStyle = "background-color: unset; width: 100%;";
    firstElement           = ESPUI.addControl(Slider, "Analog Inputs", "-", Turquoise, statusTab, &emptyCallback);
    if (dataToControl.command.setJoystick) {
        sliderXAxis = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "Joystick X-Axis", None, firstElement), clearLabelStyle);
        sliderYAxis = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "Joystick Y-Axis", None, firstElement), clearLabelStyle);
        sliderZAxis = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "Joystick Z-Axis", None, firstElement), clearLabelStyle);
        ESPUI.setEnabled(sliderXAxis, false);
        ESPUI.setEnabled(sliderYAxis, false);
        ESPUI.setEnabled(sliderZAxis, false);
    }
    if (dataToControl.command.setFeedrate) {
        sliderFeedrate = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "Feedrate Poti", None, firstElement), clearLabelStyle);
        ESPUI.setEnabled(sliderFeedrate, false);
    }
    if (dataToControl.command.setRotationSpeed) {
        sliderRotationSpeed = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "Rotation Speed Poti", None, firstElement), clearLabelStyle);
        ESPUI.setEnabled(sliderRotationSpeed, false);
    }
    if (dataToColdEnd.command.setPotMist) {
        sliderColdEndMist = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "ColdEnd Mist", None, firstElement), clearLabelStyle);
        ESPUI.setEnabled(sliderColdEndMist, false);
    }
    if (dataToColdEnd.command.setPotSpit) {
        sliderColdEndSpit = ESPUI.addControl(Slider, "", "0", None, firstElement, &emptyCallback);
        ESPUI.setElementStyle(ESPUI.addControl(Label, "", "ColdEnd Spit", None, firstElement), clearLabelStyle);
        ESPUI.setEnabled(sliderColdEndSpit, false);
    }

    ESPUI.setElementStyle(firstElement, "display:none;");

    // Digital inputs
    firstButton = ESPUI.addControl(ControlType::Button, "Digital Inputs", "Button A", ControlColor::Turquoise, statusTab, &emptyCallback);
    if (dataToControl.command.setOk) {
        okButton = ESPUI.addControl(ControlType::Button, "", "OK", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(okButton, false);
    }
    if (dataToControl.command.setAutosquare) {
        autosquareButton = ESPUI.addControl(ControlType::Button, "", "Autosquare", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(autosquareButton, false);
    }
    if (dataToControl.command.setMotorStart) {
        motorStartButton = ESPUI.addControl(ControlType::Button, "", "Motor Start", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(motorStartButton, false);
    }
    if (dataToControl.command.setProgramStart) {
        programmStartButton = ESPUI.addControl(ControlType::Button, "", "Program Start", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(programmStartButton, false);
    }
    if (dataToControl.command.setAxisSelect) {
        axisXSelectButton = ESPUI.addControl(ControlType::Button, "", "Axis X Select", ControlColor::None, firstButton, &emptyCallback);
        axisYSelectButton = ESPUI.addControl(ControlType::Button, "", "Axis Y Select", ControlColor::None, firstButton, &emptyCallback);
        axisZSelectButton = ESPUI.addControl(ControlType::Button, "", "Axis Z Select", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(axisXSelectButton, false);
        ESPUI.setEnabled(axisYSelectButton, false);
        ESPUI.setEnabled(axisZSelectButton, false);
    }
    if (dataToControl.command.setEna) {
        enaButton = ESPUI.addControl(ControlType::Button, "", "Ena", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(enaButton, false);
    }
    if (dataToControl.command.setSpeed1) {
        speed1Button = ESPUI.addControl(ControlType::Button, "", "Speed 1", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(speed1Button, false);
    }
    if (dataToControl.command.setSpeed2) {
        speed2Button = ESPUI.addControl(ControlType::Button, "", "Speed 2", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(speed2Button, false);
    }
    if (dataToControl.command.setOutput1) {
        output1Button = ESPUI.addControl(ControlType::Button, "", "Output 1", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(output1Button, false);
    }
    if (dataToControl.command.setOutput2) {
        output2Button = ESPUI.addControl(ControlType::Button, "", "Output 2", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(output2Button, false);
    }
    if (dataToControl.command.setOutput3) {
        output3Button = ESPUI.addControl(ControlType::Button, "", "Output 3", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(output3Button, false);
    }
    if (dataToControl.command.setOutput4) {
        output4Button = ESPUI.addControl(ControlType::Button, "", "Output 4", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(output4Button, false);
    }
    if (dataToColdEnd.command.setInMist) {
        coldEndMistButton = ESPUI.addControl(ControlType::Button, "", "ColdEnd Mist", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(coldEndMistButton, false);
    }
    if (dataToColdEnd.command.setInAir) {
        coldEndAirButton = ESPUI.addControl(ControlType::Button, "", "ColdEnd Air", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(coldEndAirButton, false);
    }
    if (dataToColdEnd.command.setInFast) {
        coldEndFastButton = ESPUI.addControl(ControlType::Button, "", "ColdEnd Fast", ControlColor::None, firstButton, &emptyCallback);
        ESPUI.setEnabled(coldEndFastButton, false);
    }
    ESPUI.setElementStyle(firstButton, "display:none;");

    // Show configuration tab
    showConfigurationTab = ESPUI.addControl(Tab, "", "Show Configuration");
    // clang-format off
    String controlElements = "<table>"
            "<tr style='border:1px solid black'><th>Input</th><th>Function</th></tr>"
            "<tr style='border:1px solid black'><td>Joystick X:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_joystickX]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Joystick Y:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_joystickY]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Joystick Z:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_joystickZ]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Feedrate:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_feedrate]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Rotation Speed:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_rotationSpeed]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>OK:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_okButton]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Autosquare:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_autosquareButton]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Motor Start:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_motorStartButton]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Program Start:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_programStartButton]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Axis X Select:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_axisXSelect]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Axis Y Select:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_axisYSelect]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Axis Z Select:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_axisZSelect]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Button 1:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_button1]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Button 2:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_button2]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Button 3:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_button3]]+"</td></tr>"
            "<tr style='border:1px solid black'><td>Button 4:</td><td>"+ allInputFunctions[mainConfig.inputs[Inputs::in_button4]]+"</td></tr>"
            "</table>";
    // clang-format on
    statusInputMapping = ESPUI.addControl(Label, "Input to function mapping", controlElements, Carrot, showConfigurationTab);

    // Edit configuration tab
    editConfigurationTab = ESPUI.addControl(Tab, "", "Edit Configuration");
    // Analog Inputs
    ESPUI.addControl(Separator, "Mapping Analog Inputs - these can be used for analog functions", "", None, editConfigurationTab);
    uiHandles[Inputs::in_joystickX] =
        ESPUI.addControl(Select, SETTING_LABEL("Joystick X", KEY_INPUT_PREFIX "joystick_x"), String((int) mainConfig.inputs[Inputs::in_joystickX]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_joystickX);
    for (auto const &v : analogInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_joystickX]);
    }
    uiHandles[Inputs::in_joystickY] =
        ESPUI.addControl(Select, SETTING_LABEL("Joystick Y", KEY_INPUT_PREFIX "joystick_y"), String((int) mainConfig.inputs[Inputs::in_joystickY]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_joystickY);
    for (auto const &v : analogInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_joystickY]);
    }
    uiHandles[Inputs::in_joystickZ] =
        ESPUI.addControl(Select, SETTING_LABEL("Joystick Z", KEY_INPUT_PREFIX "joystick_z"), String((int) mainConfig.inputs[Inputs::in_joystickZ]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_joystickZ);
    for (auto const &v : analogInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_joystickZ]);
    }
    uiHandles[Inputs::in_feedrate] =
        ESPUI.addControl(Select, SETTING_LABEL("Feedrate", KEY_INPUT_PREFIX "feedrate"), String((int) mainConfig.inputs[Inputs::in_feedrate]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_feedrate);
    for (auto const &v : analogInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_feedrate]);
    }
    uiHandles[Inputs::in_rotationSpeed] =
        ESPUI.addControl(Select, SETTING_LABEL("Rotation Speed", KEY_INPUT_PREFIX "rotation_speed"), String((int) mainConfig.inputs[Inputs::in_rotationSpeed]),
                         Wetasphalt, editConfigurationTab, extendedCallback, (void *) Inputs::in_rotationSpeed);
    for (auto const &v : allInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_rotationSpeed]);
    }
    uiHandles[Inputs::in_programStartButton] =
        ESPUI.addControl(Select, SETTING_LABEL("Program Start Button", KEY_INPUT_PREFIX "program_start_button"), String((int) mainConfig.inputs[Inputs::in_programStartButton]),
                         Wetasphalt, editConfigurationTab, extendedCallback, (void *) Inputs::in_programStartButton);
    for (auto const &v : allInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_programStartButton]);
    }

    // Digital Inputs
    ESPUI.addControl(Separator, "Mapping Digital Inputs - these can be used for digital functions ", "", None, editConfigurationTab);

    uiHandles[Inputs::in_okButton] =
        ESPUI.addControl(Select, SETTING_LABEL("OK Button", KEY_INPUT_PREFIX "ok_button"), String((int) mainConfig.inputs[Inputs::in_okButton]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_okButton);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_okButton]);
    }
    uiHandles[Inputs::in_autosquareButton] =
        ESPUI.addControl(Select, SETTING_LABEL("Auto Square Button", KEY_INPUT_PREFIX "autosquare_button"), String((int) mainConfig.inputs[Inputs::in_autosquareButton]),
                         Wetasphalt, editConfigurationTab, extendedCallback, (void *) Inputs::in_autosquareButton);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_autosquareButton]);
    }
    uiHandles[Inputs::in_motorStartButton] =
        ESPUI.addControl(Select, SETTING_LABEL("Motor Start Button", KEY_INPUT_PREFIX "motor_start_button"), String((int) mainConfig.inputs[Inputs::in_motorStartButton]),
                         Wetasphalt, editConfigurationTab, extendedCallback, (void *) Inputs::in_motorStartButton);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_motorStartButton]);
    }
    uiHandles[Inputs::in_axisXSelect] =
        ESPUI.addControl(Select, SETTING_LABEL("Axis X Select", KEY_INPUT_PREFIX "axis_x_select"), String((int) mainConfig.inputs[Inputs::in_axisXSelect]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_axisXSelect);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_axisXSelect]);
    }
    uiHandles[Inputs::in_axisYSelect] =
        ESPUI.addControl(Select, SETTING_LABEL("Axis Y Select", KEY_INPUT_PREFIX "axis_y_select"), String((int) mainConfig.inputs[Inputs::in_axisYSelect]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_axisYSelect);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_axisYSelect]);
    }
    uiHandles[Inputs::in_axisZSelect] =
        ESPUI.addControl(Select, SETTING_LABEL("Axis Z Select", KEY_INPUT_PREFIX "axis_z_select"), String((int) mainConfig.inputs[Inputs::in_axisZSelect]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_axisZSelect);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_axisZSelect]);
    }
    uiHandles[Inputs::in_button1] =
        ESPUI.addControl(Select, SETTING_LABEL("Button 1", KEY_INPUT_PREFIX "button_1"), String((int) mainConfig.inputs[Inputs::in_button1]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_button1);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_button1]);
    }
    uiHandles[Inputs::in_button2] =
        ESPUI.addControl(Select, SETTING_LABEL("Button 2", KEY_INPUT_PREFIX "button_2"), String((int) mainConfig.inputs[Inputs::in_button2]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_button2);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_button2]);
    }
    uiHandles[Inputs::in_button3] =
        ESPUI.addControl(Select, SETTING_LABEL("Button 3", KEY_INPUT_PREFIX "button_3"), String((int) mainConfig.inputs[Inputs::in_button3]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_button3);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_button3]);
    }

    uiHandles[Inputs::in_button4] =
        ESPUI.addControl(Select, SETTING_LABEL("Button 4", KEY_INPUT_PREFIX "button_4"), String((int) mainConfig.inputs[Inputs::in_button4]), Wetasphalt,
                         editConfigurationTab, extendedCallback, (void *) Inputs::in_button4);
    for (auto const &v : digitalInputFunctions) {
        ESPUI.addControl(Option, v.c_str(), functionValue(v), None, uiHandles[Inputs::in_button4]);
    }
    // Display
    ESPUI.addControl(Separator, "Display Settings ", "", None, editConfigurationTab);
    displayMode = ESPUI.addControl(Select, SETTING_LABEL("Display Mode - Can be checked directly on the screen. Resets after restart if not saved.", KEY_DISPLAY_MODE),
                                   displayModeMapping[mainConfig.displayMode], Wetasphalt, editConfigurationTab, &displayModeCallback);
    for (auto const &v : displayModeMapping) {
        ESPUI.addControl(Option, v.c_str(), v, None, displayMode);
    }
    // Communication
    ESPUI.addControl(Separator, "Communication Settings ", "", None, editConfigurationTab);
    communicationMode = ESPUI.addControl(Select, SETTING_LABEL("Communication Mode to OCS2.", KEY_COMMUNICATION_MODE), communicationModeMapping[mainConfig.communicationMode],
                                         Wetasphalt, editConfigurationTab, &communicationModeCallback);
    for (auto const &v : communicationModeMapping) {
        ESPUI.addControl(Option, v.c_str(), v, None, communicationMode);
    }
    // Wifi default on
    String labelText =
        "Wifi default on"
        "<br/><br/><small>When enabled, the Wifi (hotspot or connection to the configured network) will be started automatically on boot.</small>"
        "<br/><br/><small>When disabled, the Wifi will be started only when the menu button on the PCB is pressed</small>";
    uint16_t label = ESPUI.addControl(Label, SETTING_LABEL("Wifi", KEY_WIFI_DEFAULT_ON), labelText, Carrot, editConfigurationTab);
    ESPUI.setElementStyle(label, clearLabelStyle);
    String state = mainConfig.wifiDefaultOn ? "1" : "0";
    ESPUI.addControl(Switcher, "", state, Dark, label, &wifiModeCallback);
    // OCS2 Mac Address
    ESPUI.addControl(Number, SETTING_LABEL("OCS2 Wireless ID(0-255) - Has to match the setting in the OCS2 ESP32 - default 0", KEY_OCS2_WIRELESS_ID),
                     String(mainConfig.ocs2MacAddressCustomByte), Wetasphalt, editConfigurationTab,
                     [](Control *sender, int type) { mainConfig.ocs2MacAddressCustomByte = sender->value.toInt(); });
    // WiFi network (station mode)
    ESPUI.addControl(Separator, "WiFi Network ", "", None, editConfigurationTab);
    String wifiLabelText =
        "Connect to WiFi network"
        "<br/><br/><small>If a SSID is set, the panel connects to this WiFi network instead of opening its own hotspot. "
        "The webinterface is then reachable via the IP address assigned by your router or via http://&lt;hostname&gt;.local</small>"
        "<br/><br/><small>If the network can not be reached, the hotspot is started as fallback after some seconds.</small>"
        "<br/><br/><small>Important: ESP-NOW uses the channel of your WiFi network then. The OCS2 and ColdEnd32 have to use the "
        "same channel, e.g. by connecting them to the same network.</small>"
        "<br/><br/><small>Leave the SSID empty to use the hotspot.</small>";
    ESPUI.setElementStyle(ESPUI.addControl(Label, "WiFi Network", wifiLabelText, Carrot, editConfigurationTab), clearLabelStyle);
    ESPUI.addControl(Text, SETTING_LABEL("WiFi SSID (empty = hotspot)", KEY_WIFI_SSID), String(mainConfig.wifiSsid), Wetasphalt, editConfigurationTab,
                     [](Control *sender, int type) {
                         copyToConfigString(mainConfig.wifiSsid, sizeof(mainConfig.wifiSsid), sender->value);
                     });
    // The stored password is never sent to the browser. Leave the field empty to keep the stored password.
    uint16_t wifiPasswordInput = ESPUI.addControl(
        Text, mainConfig.wifiPassword[0] ? SETTING_LABEL("WiFi Password (saved - leave empty to keep it)", KEY_WIFI_PASSWORD)
                                    : SETTING_LABEL("WiFi Password", KEY_WIFI_PASSWORD), "", Wetasphalt,
        editConfigurationTab, [](Control *sender, int type) {
            if (sender->value.length() > 0) {
                copyToConfigString(mainConfig.wifiPassword, sizeof(mainConfig.wifiPassword), sender->value);
            }
        });
    ESPUI.setInputType(wifiPasswordInput, "password");
    ESPUI.addControl(Text, SETTING_LABEL("Hostname (empty = OCS2-Panel)", KEY_WIFI_HOSTNAME), String(mainConfig.wifiHostname), Wetasphalt, editConfigurationTab,
                     [](Control *sender, int type) { copyHostnameToConfig(sender->value); });

    // Security: passwords are never sent to the browser. Empty fields keep the stored value.
    ESPUI.addControl(Separator, "Security ", "", None, editConfigurationTab);
    String securityLabelText =
        "Passwords"
        "<br/><br/><small>Hotspot password: WPA2 password of the panel's own hotspot, 8-63 characters.</small>"
        "<br/><br/><small>Login: the browser asks for user and password before the webinterface and the firmware update "
        "page can be used. The diagnostics page /diag stays reachable without login.</small>"
        "<br/><br/><small>Leave a password field empty to keep the stored password.</small>"
        "<br/><br/><small><b>Forgotten password:</b> hold the menu button on the PCB while powering on the panel. Then "
        "hotspot and webinterface run without passwords until the next restart and new passwords can be set.</small>";
    ESPUI.setElementStyle(ESPUI.addControl(Label, "Security", securityLabelText, Carrot, editConfigurationTab), clearLabelStyle);
    securityStatusLabel = ESPUI.addControl(Label, "Security status", securityStatusText(), Dark, editConfigurationTab);

    uint16_t hotspotPasswordInput = ESPUI.addControl(
        Text, SETTING_LABEL("Hotspot password (8-63 characters)", KEY_HOTSPOT_PASSWORD), "", Wetasphalt, editConfigurationTab, [](Control *sender, int type) {
            size_t length = sender->value.length();
            if (length == 0) {
                return;
            }
            if (length < 8 || length > 63) {
                ESPUI.updateLabel(securityStatusLabel, "<b>Hotspot password not changed: it needs 8-63 characters.</b><br/>" +
                                                           securityStatusText());
                return;
            }
            copyToConfigString(mainConfig.hotspotPassword, sizeof(mainConfig.hotspotPassword), sender->value);
            DPRINTLN("Security: hotspot password changed (active after Save & Restart)");
            ESPUI.updateLabel(securityStatusLabel, securityStatusText());
        });
    ESPUI.setInputType(hotspotPasswordInput, "password");

    ESPUI.addControl(Text, SETTING_LABEL("Login user (empty = admin)", KEY_WEB_USERNAME), String(mainConfig.webUsername), Wetasphalt, editConfigurationTab,
                     [](Control *sender, int type) {
                         copyToConfigString(mainConfig.webUsername, sizeof(mainConfig.webUsername), sender->value);
                         DPRINTLN("Security: login user changed to '" + sender->value + "'");
                         ESPUI.updateLabel(securityStatusLabel, securityStatusText());
                     });
    uint16_t webPasswordInput =
        ESPUI.addControl(Text, SETTING_LABEL("Login password (6-64 characters)", KEY_WEB_PASSWORD), "", Wetasphalt, editConfigurationTab, [](Control *sender, int type) {
            size_t length = sender->value.length();
            if (length == 0) {
                return;
            }
            if (length < 6 || length > 64) {
                ESPUI.updateLabel(securityStatusLabel, "<b>Login password not changed: it needs 6-64 characters.</b><br/>" +
                                                           securityStatusText());
                return;
            }
            copyToConfigString(mainConfig.webPassword, sizeof(mainConfig.webPassword), sender->value);
            DPRINTLN("Security: login password changed (active after Save & Restart)");
            ESPUI.updateLabel(securityStatusLabel, securityStatusText());
        });
    ESPUI.setInputType(webPasswordInput, "password");


    String websocketLabelText =
        "Login also for the websocket"
        "<br/><br/><small>All actions of the webinterface run over a websocket connection. Some browsers do not send the "
        "login for it - if the page loads but does not react, switch this off. Then only loading the pages is protected.</small>";
    uint16_t websocketLabel = ESPUI.addControl(Label, SETTING_LABEL("Websocket", KEY_WEB_LOGIN_PROTECT_WEBSOCKET), websocketLabelText, Carrot, editConfigurationTab);
    ESPUI.setElementStyle(websocketLabel, clearLabelStyle);
    ESPUI.addControl(Switcher, "", mainConfig.webLoginSkipWebsocket ? "0" : "1", Dark, websocketLabel, [](Control *sender, int type) {
        mainConfig.webLoginSkipWebsocket = sender->value != "1";
        ESPUI.updateLabel(securityStatusLabel, securityStatusText());
    });

    uint16_t removePasswordsButton = ESPUI.addControl(Button, "Remove hotspot password and login", "Remove passwords", Alizarin, editConfigurationTab,
                     [](Control *sender, int type) {
                         if (type != B_UP) {
                             return;
                         }
                         mainConfig.hotspotPassword[0] = '\0';
                         mainConfig.webPassword[0]     = '\0';
                         DPRINTLN("Security: passwords removed (active after Save & Restart)");
                         ESPUI.updateLabel(securityStatusLabel, securityStatusText());
                     });

    // Actions: they are in the menu top right (custom JS below), like in the mainboard webinterface. The buttons are
    // not shown in the page (visible = false), the menu sends their press/release messages over the websocket.
    uint16_t saveButton  = ESPUI.addControl(Button, "Save Configuration and Restart ESP32", "Save & Restart", Peterriver,
                                            editConfigurationTab, &saveAndRestartCallback);
    uint16_t resetButton = ESPUI.addControl(Button, "Reset Configuration to Defaults and Restart ESP32", "Reset & Restart", Alizarin,
                                            editConfigurationTab, &resetAndRestartCallback);
    ESPUI.getControl(saveButton)->visible  = false;
    ESPUI.getControl(resetButton)->visible = false;

    // Calibration Tab
    calibrationTab = ESPUI.addControl(Tab, "", "Calibration");
    // clang-format off
    String curCalibrationConfig = "<table>"
        "<tr style='border:1px solid black'><td>Joystick X Offset:</td><td>" + String(calibrationConfig.joystickOffsets[0]) + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Y Offset:</td><td>" + String(calibrationConfig.joystickOffsets[1]) + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Z Offset:</td><td>" + String(calibrationConfig.joystickOffsets[2]) + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick X Axe:</td><td>" + axeMapping[calibrationConfig.joystickAxes[0]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Y Axe:</td><td>" + axeMapping[calibrationConfig.joystickAxes[1]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Z Axe:</td><td>" + axeMapping[calibrationConfig.joystickAxes[2]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick X Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertAxis[0]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Z Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertAxis[1]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Joystick Z Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertAxis[2]] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Feedrate Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertFeedrate] + "</td></tr>"
        "<tr style='border:1px solid black'><td>Rotation Speed Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertRotationSpeed] + "</td></tr>"
        "<tr style='border:1px solid black'><td>ColdEnd Mist Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertColdEndMistPoti] + "</td></tr>"
        "<tr style='border:1px solid black'><td>ColdEnd Spit Inverted:</td><td>" + invertAxisMapping[calibrationConfig.invertColdEndSpitPoti] + "</td></tr>"
        "</table>";
    // clang-format on
    statusCalibrationConfig = ESPUI.addControl(Label, "calibration configuration", curCalibrationConfig, Carrot, calibrationTab);
    ESPUI.addControl(Separator, "Actions ", "", None, calibrationTab);
    ESPUI.addControl(Button, "Start Calibration", "Start", Peterriver, calibrationTab, &startCalibrationCallback);

    // Send the UI in parts of max. 5 controls. Without a limit the ESP32 runs out of memory while building the first
    // part of the ~350 controls and crashes (JSON document + serialized string + copy in the websocket queue).
    // The size limits must stay large: ESPUI estimates 3 bytes per value character and splits ("fragments") larger
    // controls - and that fragment code crashes with ArduinoJson 7 (ESPUI 2.3.0 copies a JSON object into itself,
    // endless recursion). 8000 keeps even the large calibration/OCS2 status tables in one piece.
    WIFIDIAG::memMark("after ESPUI controls");
    ESPUI.jsonInitialDocumentSize = 8000;
    ESPUI.jsonUpdateDocumentSize  = 8000;
    ESPUI.jsonChunkNumberMax      = 5;
    // Browser side helpers (ESPUI serves them as /js/custom.js):
    // - Text fields send their value when they lose the focus. Clicking a button does not always move the focus
    //   (ESPUI prevents it for touch), so "Save & Restart" was handled before the last entered value arrived.
    //   Leave the active input field before every button press, so its value is sent first.
    // - Ask before "Reset & Restart" and "Remove passwords". The button press and release messages to the panel are
    //   only sent if the question is confirmed (works the same for mouse and touch).
    // - Check the password length directly in the browser and show a message; invalid values are not sent.
    static String customJs;
    customJs = "(function(){"
               "function leaveInput(e){var b=e.target.closest?e.target.closest('button'):null;if(!b)return;"
               "var a=document.activeElement;if(a&&a!==b&&(a.tagName==='INPUT'||a.tagName==='TEXTAREA'))a.blur();}"
               "document.addEventListener('mousedown',leaveInput,true);"
               "document.addEventListener('touchstart',leaveInput,true);"
               "function check(id,min,max,name){document.addEventListener('change',function(e){"
               "if(e.target.id!=='text'+id)return;var l=e.target.value.length;"
               "if(l>0&&(l<min||l>max)){e.stopPropagation();e.target.value='';"
               "alert(name+' not changed: it needs '+min+' to '+max+' characters.');}},true);}"
               "check(" + String(hotspotPasswordInput) + ",8,63,'Hotspot password');"
               "check(" + String(webPasswordInput) + ",6,64,'Login password');"
               "var ask={};ask['" + String(saveButton) + "']='Save the configuration and restart the panel?';"
               "ask['" + String(resetButton) + "']='Reset ALL settings to the defaults and restart the panel?\\n"
               "WiFi, input mapping and passwords will be lost.';"
               "ask['" + String(removePasswordsButton) + "']='Remove the hotspot password and the login?';"
               "var ok={},send=WebSocket.prototype.send;WebSocket.prototype.send=function(m){var p=String(m).split(':');"
               "if((p[0]==='bdown'||p[0]==='bup')&&ask[p[1]]){if(p[0]==='bdown'){ok[p[1]]=window.confirm(ask[p[1]]);"
               "if(!ok[p[1]])return;}else{if(!ok[p[1]])return;ok[p[1]]=false;}}return send.call(this,m);};"
               // Menu (burger) top right: pages and actions, like the mainboard webinterface. custom.js is loaded in the
               // <head>, so the menu is built when the page has been loaded.
               "function buildMenu(){var h=document.querySelector('body>div:first-of-type h4');if(!h||document.getElementById('menuBtn'))return;"
               "var mb=document.createElement('button');mb.id='menuBtn';mb.type='button';mb.title='Menu';"
               "mb.setAttribute('aria-label','Menu');mb.setAttribute('aria-expanded','false');mb.innerHTML='<span></span>';"
               "var m=document.createElement('div');m.id='menu';m.hidden=true;m.innerHTML="
#ifdef USE_OTA_UPDATE
               "\"<a href='/ota'>Firmware update</a>\"+"
#endif
               "\"<a href='/config'>Settings backup</a><a href='/diag'>Diagnostics</a><hr>"
               "<button type='button' data-b='" + String(saveButton) + "'>Save &amp; Restart</button>"
               "<button type='button' class='danger' data-b='" + String(resetButton) + "'>Reset to defaults</button><hr>"
               "<small>Firmware " FIRMWARE_VERSION "</small>\";"
               "h.appendChild(mb);h.appendChild(m);"
               "var show=function(o){m.hidden=!o;mb.setAttribute('aria-expanded',o);};"
               "mb.addEventListener('click',function(e){e.stopPropagation();show(m.hidden);});"
               "document.addEventListener('click',function(e){if(!m.hidden&&!m.contains(e.target))show(false);});"
               "document.addEventListener('keydown',function(e){if(e.key==='Escape')show(false);});"
               "m.addEventListener('click',function(e){var b=e.target.closest('button');if(!b)return;show(false);"
               "var id=b.getAttribute('data-b');buttonclick(id,true);buttonclick(id,false);});}"
               "if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',buildMenu);else buildMenu();"
               // ESPUI also uses the title bar (HTML) as browser tab title - convert it to plain text before it is set
               // (correcting it afterwards makes the tab title flicker). DOMParser does not run anything.
               "var td=Object.getOwnPropertyDescriptor(Document.prototype,'title');"
               "if(td&&td.set)Object.defineProperty(document,'title',{configurable:true,"
               "get:function(){return td.get.call(document);},"
               "set:function(v){td.set.call(document,new DOMParser().parseFromString(String(v),'text/html').body.textContent);}});"
               "})();";
    ESPUI.setCustomJS(customJs.c_str());

    // Modern look, see webui_style.h
    ESPUI.setCustomCSS(WEBUI_CUSTOM_CSS);
    snprintf(headerTitle, sizeof(headerTitle), "OCS2 Panel <span>&middot; %s</span>", getWiFiHostname());
    snprintf(headerText, sizeof(headerText), "OCS2 Panel \u00b7 %s", getWiFiHostname());
    ESPUI.begin(headerTitle);
    WIFIDIAG::memMark("after ESPUI.begin (webserver)");

#ifdef USE_OTA_UPDATE
    otaHandler.setup(ESPUI.WebServer(), getWiFiHostname());
#endif

    // Settings backup: export/import as JSON file
    configExport.setup(ESPUI.WebServer());

    WIFIDIAG::memMark("after OTA setup");

    // WiFi diagnostics page
    ESPUI.WebServer()->on("/diag", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(200, "text/plain", wifiDiag.statusText());
    });

    // Login for everything the webserver serves (webinterface, websocket, /ota) - except the diagnostics page /diag,
    // which shows no passwords and should stay reachable for troubleshooting.
    // A middleware runs before every request handler, so no change in ESPUI is needed (ESPUI itself can not
    // protect the websocket, WS_AUTHENTICATION is fixed to false there).
    // No login in recovery mode (menu button held while starting) or if no password is set
    if (!CONFIGMANAGER::securityRecovery) {
        strlcpy(activeWebUsername, webLoginUsername(), sizeof(activeWebUsername));
        strlcpy(activeWebPassword, mainConfig.webPassword, sizeof(activeWebPassword));
        activeWebLoginSkipWebsocket = mainConfig.webLoginSkipWebsocket;
    }
    ESPUI.WebServer()->addMiddleware([](AsyncWebServerRequest *request, ArMiddlewareNext next) {
        if (request->url() == "/diag" || (activeWebLoginSkipWebsocket && request->url() == "/ws")) {
            next();
            return;
        }
        if (!isWebRequestAuthorized(request)) {
            request->requestAuthentication(AsyncAuthType::AUTH_BASIC, "OCS2 Panel");
            return;
        }
        next();
    });

    // Create loop task
    xTaskCreatePinnedToCore(UIHANDLER::loopTask, "uiHandler loop", 5000, this, 1, &loopTaskHandle, 1);
}

void UIHANDLER::loopTask(void *pvParameters) {
    auto *uiHandler = (UIHANDLER *) pvParameters;
    for (;;) {
        uiHandler->handleWiFi();
        wifiDiag.loop();
#ifdef USE_OTA_UPDATE
        otaHandler.loop();
#endif
        configExport.loop();

        // Update the UI every 250ms
        if (millis() - uiHandler->lastUiUpdate_MS > 250) {
            uiHandler->updateStatusUI();
            uiHandler->lastUiUpdate_MS = millis();
        }
        vTaskDelay(10);
    }
}

void UIHANDLER::updateStatusUI() {
    String wifiStatus;
    if (stationMode && WiFi.status() == WL_CONNECTED) {
        wifiStatus = "Connected to " + String(mainConfig.wifiSsid) + "<br/>IP: " + WiFi.localIP().toString() + "<br/>http://" +
                     String(getWiFiHostname()) + ".local<br/>Channel: " + String(WiFi.channel()) + ", RSSI: " + String(WiFi.RSSI()) +
                     " dBm";
    } else if (stationMode) {
        wifiStatus = "Not connected to " + String(mainConfig.wifiSsid);
    }
    if (hotspotActive) {
        if (wifiStatus.length()) {
            wifiStatus += "<br/>";
        }
        wifiStatus += "Hotspot active: " + WiFi.softAPIP().toString();
    }
    ESPUI.updateLabel(statusWiFi, wifiStatus);

    if (PROTOCOL::hasOCS2Functions) {
        if (PROTOCOL::isOCS2Connected()) {
            ESPUI.updateLabel(statusOCS2, "successful");
            ESPUI.setElementStyle(statusOCS2, emeraldColor);
            // clang-format off
            String ocs2Info = "<table>"
                "<tr style='border:1px solid black'><td>OCS2 Software Version</td><td>"+ String(dataToClient.softwareVersion) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Temperature 1</td><td>"+ String(dataToClient.temperatures[0]) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Temperature 2</td><td>"+ String(dataToClient.temperatures[1]) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Spindle running</td><td>"+ String(dataToClient.spindelState) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Alarm triggered</td><td>"+ String(dataToClient.alarmState) +"</td></tr>"
                "<tr style='border:1px solid black'><td>This panel is ignored?</td><td>"+ String(dataToClient.peerIgnored) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare X Active?</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[0].axisActive] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Y Active?</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[1].axisActive] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Z Active?</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[2].axisActive] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare X1 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[0].axisMotor1State] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare X2 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[0].axisMotor2State] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Y1 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[1].axisMotor1State] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Y2 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[1].axisMotor2State] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Z1 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[2].axisMotor1State] +"</td></tr>"
                "<tr style='border:1px solid black'><td>Autosquare Z2 State</td><td>"+ autosquareStateMapping[dataToClient.autosquareState[2].axisMotor2State] +"</td></tr>"
                "</table>";
            // clang-format on
            ESPUI.updateLabel(statusOCS2Data, ocs2Info);
            ESPUI.updateVisibility(statusOCS2Data, true);
        } else {
            ESPUI.updateLabel(statusOCS2, "failed");
            ESPUI.setElementStyle(statusOCS2, alizarinColor);
            ESPUI.updateVisibility(statusOCS2Data, false);
        }
    } else {
        ESPUI.updateLabel(statusOCS2, "off -> no ocs2 function mapped");
    }

    if (PROTOCOL::hasColdEndFunctions) {
        if (PROTOCOL::isColdEndConnected()) {
            ESPUI.updateLabel(statusColdEnd, "successful");
            ESPUI.setElementStyle(statusColdEnd, emeraldColor);
            // clang-format off
            String coldEndInfo = "<table>"
                "<tr style='border:1px solid black'><td>Cooland Valve</td><td>"+ String(dataFromColdEnd.coolantValve) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Air Valve</td><td>"+ String(dataFromColdEnd.airValve) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Spit Mode running?</td><td>"+ String(dataFromColdEnd.spitMode) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Mist value(rpm)</td><td>"+ String(dataFromColdEnd.mist_val) +"</td></tr>"
                "<tr style='border:1px solid black'><td>Spit value(s)</td><td>"+ String(dataFromColdEnd.spit_val) +"</td></tr>"
                "</table>";
            // clang-format on
            ESPUI.updateLabel(statusColdEndData, coldEndInfo);
            ESPUI.updateVisibility(statusColdEndData, true);
        } else {
            ESPUI.updateLabel(statusColdEnd, "failed");
            ESPUI.setElementStyle(statusColdEnd, alizarinColor);
            ESPUI.updateVisibility(statusColdEndData, false);
        }
    } else {
        ESPUI.updateLabel(statusColdEnd, "off -> no ColdEnd function mapped");
    }
    // Update Analog Inputs
    this->updateSliderHelper(dataToControl.command.setJoystick, map(dataToControl.joystickX, 0, 1023, 0, 100), &sliderXAxis);
    this->updateSliderHelper(dataToControl.command.setJoystick, map(dataToControl.joystickY, 0, 1023, 0, 100), &sliderYAxis);
    this->updateSliderHelper(dataToControl.command.setJoystick, map(dataToControl.joystickZ, 0, 1023, 0, 100), &sliderZAxis);
    this->updateSliderHelper(dataToControl.command.setFeedrate, map(dataToControl.feedrate, 0, 1023, 0, 100), &sliderFeedrate);
    this->updateSliderHelper(dataToControl.command.setRotationSpeed, map(dataToControl.rotationSpeed, 0, 1023, 0, 100),
                             &sliderRotationSpeed);
    this->updateSliderHelper(dataToColdEnd.command.setPotMist, map(dataToColdEnd.pot_mist, 0, 4095, 0, 100), &sliderColdEndMist);
    this->updateSliderHelper(dataToColdEnd.command.setPotSpit, map(dataToColdEnd.pot_spit, 0, 4095, 0, 100), &sliderColdEndSpit);

    // Update Digital Inputs
    this->updateButtonStyleHelper(dataToControl.command.setOk, dataToControl.ok, &okButton);
    this->updateButtonStyleHelper(dataToControl.command.setAutosquare, dataToControl.autosquare, &autosquareButton);
    this->updateButtonStyleHelper(dataToControl.command.setMotorStart, dataToControl.motorStart, &motorStartButton);
    this->updateButtonStyleHelper(dataToControl.command.setProgramStart, dataToControl.programStart, &programmStartButton);
    this->updateButtonStyleHelper(dataToControl.command.setAxisSelect, dataToControl.selectAxisX, &axisXSelectButton);
    this->updateButtonStyleHelper(dataToControl.command.setAxisSelect, dataToControl.selectAxisY, &axisYSelectButton);
    this->updateButtonStyleHelper(dataToControl.command.setAxisSelect, dataToControl.selectAxisZ, &axisZSelectButton);
    this->updateButtonStyleHelper(dataToControl.command.setEna, dataToControl.ena, &enaButton);
    this->updateButtonStyleHelper(dataToControl.command.setSpeed1, dataToControl.speed1, &speed1Button);
    this->updateButtonStyleHelper(dataToControl.command.setSpeed2, dataToControl.speed2, &speed2Button);
    this->updateButtonStyleHelper(dataToControl.command.setOutput1, dataToControl.output1, &output1Button);
    this->updateButtonStyleHelper(dataToControl.command.setOutput2, dataToControl.output2, &output2Button);
    this->updateButtonStyleHelper(dataToControl.command.setOutput3, dataToControl.output3, &output3Button);
    this->updateButtonStyleHelper(dataToControl.command.setOutput4, dataToControl.output4, &output4Button);
    this->updateButtonStyleHelper(dataToColdEnd.command.setInMist, dataToColdEnd.in_mist, &coldEndMistButton);
    this->updateButtonStyleHelper(dataToColdEnd.command.setInAir, dataToColdEnd.in_air, &coldEndAirButton);
    this->updateButtonStyleHelper(dataToColdEnd.command.setInFast, dataToColdEnd.in_fast, &coldEndFastButton);
}

void UIHANDLER::updateSliderHelper(bool enabled, uint16_t value, uint16_t *uiHandle) {
    if (enabled) {
        ESPUI.updateSlider(*uiHandle, value);
    }
}

void UIHANDLER::updateButtonStyleHelper(bool enabled, bool active, uint16_t *uiHandle) {
    if (enabled) {
        if (active) {
            ESPUI.setElementStyle(*uiHandle, emeraldColor);
        } else {
            ESPUI.setElementStyle(*uiHandle, alizarinColor);
        }
    }
}

UIHANDLER uiHandler;