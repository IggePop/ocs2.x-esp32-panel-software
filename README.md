# OPEN-CNC-Shield 2.x ESP32 Panel Software

This project contains the software for an ESP32 handwheel as an remote control for the OPEN-CNC-Shield 2.x or/and the ColdEnd32.
The corresponding ESP32 software of the OPEN-CNC-Shield ESP32 can be found here: [OPEN-CNC-Shield 2.x ESP32 Software](https://github.com/timo1235/ocs2.x-esp32-software).
The corresponding ESP32 software of the ColdEnd32 can be found here: [ColdEnd32 fork with WiFi functionalities](https://github.com/timo1235/ColdEND32-WiFi).

## Howto install - Web flasher
Visit the [Firmware installer page](https://timo1235.github.io/ocs2.x-esp32-panel-software/) and follow the steps. No compiling etc required.

## Howto install - VSCode - old way

Open this project folder in VS Code with PlatformIO IDE and upload it to the ESP32. A good documentation how to get the IDE up and running can be found here:
[Getting Started with VS Code and PlatformIO IDE](https://randomnerdtutorials.com/vs-code-platformio-ide-esp32-esp8266-arduino/)

## Configuration

The configuration is made in the webinterface of the ESP32. Just connect to the ESP32 via WiFi and open the IP address in your browser. The default IP address is '192.168.4.1'.

## Features implemented

- Read inputs and send them via Wifi to the Shield ESP32 [OCS2 ESP32 Software](https://github.com/timo1235/ocs2.x-esp32-software)
- Read inputs and send them via Wifi to the ColdEnd ESP32 [ColdEnd32 fork with WiFi functionalities](https://github.com/timo1235/ColdEND32-WiFi)
- Show the current status on a i2c display
- Calibrate all analog inputs like the joystick axes and feedrate and rotation speed poti
  - very useful if the axes are swaped or the middle position is not right
- Choose or automatically switch between WiFi and Serial(RJ45) communication with the OPEN-CNC-Shield 2

## Webinterface

The webinterface is automatically started after the software is uploaded to the esp32. You can connect to the esp32 via WiFi - it creates an hotspot named like `ESP32-Panel-XXXXXX`. Connect to that hotspot and open the browser, if I does not start automatically. The address of the webinterface should be http://192.168.4.1.

### Connect to your own WiFi network

Instead of opening its own hotspot, the panel can connect to your WiFi network. Enter the SSID, password and optionally a hostname in the `WiFi Network` section of the `Edit Configuration` tab and click on `Save & Restart` in the menu (top right). After the restart the webinterface is reachable via the IP address assigned by your router (shown on the serial monitor and in the status tab) or via `http://<hostname>.local` (default `http://ocs2-panel.local`).

- If the WiFi network can not be reached within 20 seconds, the panel starts its hotspot as fallback, so you can still fix the settings (e.g. a wrong password). Every minute it retries to connect - but only while nobody is connected to the hotspot - and stops the hotspot once connected.
- Leave the SSID empty to use the hotspot again.
- Important: ESP-NOW (the wireless connection to the OCS2 and ColdEnd32) uses the channel of your WiFi network then. The OCS2 ESP32 and ColdEnd32 have to use the same channel - the easiest way is to connect them to the same WiFi network as well.

<img src="docs/assets/webinterface_status.png" width="300" />
<img src="docs/assets/webinterface_show_configuration.png" width="300" />
<img src="docs/assets/webinterface_edit_configuration.png" width="800" />
<img src="docs/assets/webinterface_calibration.png" width="300" />

### Firmware files

Every build (`pio run`) writes these files to `docs/firmware`:

| File | Flash address | Configuration |
|---|---|---|
| `esp32_panel_latest.bin` | `0x0` | **erased** - complete image for the first installation and the web flash tool |
| `esp32_panel_update_app_0x10000.bin` | `0x10000` | kept - use it for updates via USB or OTA |
| `esp32_panel_update_otadata_0xe000.bin` | `0xe000` | kept - flash it together with the app file via USB, so the panel boots the new app (necessary after an OTA update) |

Update via USB with esptool and keep the configuration:
```
esptool.py --chip esp32 write_flash 0xe000 esp32_panel_update_otadata_0xe000.bin 0x10000 esp32_panel_update_app_0x10000.bin
```
With [esptool-js](https://espressif.github.io/esptool-js/) in the browser add both files with their addresses. Do not use "Erase Flash".

The web flash tool (`docs/index.html`) flashes bootloader, partition table, otadata and app separately (`esp32_panel_bootloader_0x1000.bin`, `esp32_panel_partitions_0x8000.bin` + the two update files). It asks whether the device should be erased - choose not to erase to keep the configuration.

### Firmware update over WiFi (OTA)

While the webinterface is running, the firmware can be updated over WiFi - no USB cable needed. The configuration is kept.

- **Webinterface:** Open `http://192.168.4.1/ota` - or `http://<ip>/ota` / `http://ocs2-panel.local/ota` if the panel is connected to your WiFi network - (or `Firmware update` in the menu top right) and upload `docs/firmware/esp32_panel_update_app_0x10000.bin` (or `.pio/build/ESP32-Panel/firmware.bin`, same file). Note: the merged `docs/firmware/esp32_panel_latest.bin` for the web flash tool can not be used for OTA updates.
- **PlatformIO:** `pio run -e ESP32-Panel-OTA -t upload` uploads the firmware to `/ota` with `curl` (hotspot: `192.168.4.1`, otherwise change `upload_port` in `platformio.ini` to the IP or hostname of the panel). If a login is set, add it as `upload_flags = -uuser:password` (one word, no space after `-u`). Without PlatformIO: `curl -F "firmware=@esp32_panel_update_app_0x10000.bin" http://<panel>/ota`.
- **Password:** the update page is protected by the login of the webinterface (see below).
- To disable OTA updates completely, comment out `#define USE_OTA_UPDATE` in `src/configuration.h`.

### Password protection

By default the hotspot is open and everybody connected to it can change the configuration. Passwords are set in the `Edit Configuration` tab, section `Security`, and become active after `Save & Restart` (menu top right):

- **Hotspot password** - WPA2 password for the panel's own hotspot (8 to 63 characters).
- **Login user / Login password** - the browser asks for them. The password needs 6 to 64 characters. The login protects the webinterface and the firmware update page `/ota`. The diagnostics page `/diag` stays reachable without login (it shows no passwords, but e.g. the name of the WiFi network). Without a login password there is no login.
- **Login also for the websocket** (on by default) - all actions of the webinterface run over a websocket connection. Some browsers do not send the login for it. If the page loads but does not react, switch this off - then only loading the pages is protected.
- **Remove passwords** - removes the hotspot password and the login.

Passwords are never sent to the browser. Leave a password field empty to keep the stored password. `Reset to defaults` in the menu removes them as well.

**Forgotten password:** hold the menu button on the PCB while powering on the panel. Then hotspot and webinterface run without passwords until the next restart, and new passwords can be set.

### Settings backup (export / import)

Below each setting in the `Edit Configuration` tab its name is shown in fixed width font, e.g. `wifi_hostname`. These names are the keys of the settings file:

- **Export:** open `http://<panel>/config` (`Settings backup` in the menu top right) and click `Download settings`. The file `ocs2-panel-settings.json` contains all settings and the calibration. Passwords (WiFi, hotspot, login) are **not** exported.
- **Import:** select such a file on the same page and click `Import & Restart`. The file is checked completely first - if a value is invalid, nothing is changed and the error is shown. Settings missing in the file (e.g. the passwords) keep their current value, unknown keys are ignored. Passwords can be added to the file by hand (`wifi_password`, `hotspot_password` with 8-63 characters, `web_password` with 6-64 characters; an empty value removes the password).
- The page is protected by the login of the webinterface. Without PlatformIO: `curl -o settings.json http://<panel>/config/export` and `curl -F "config=@settings.json" http://<panel>/config/import` (with login: add `-uuser:password`).

### Disable webinterface

The webinterface functionality does not interfere with the normal functionality of the esp32. But If you want to disable the webinterface, just comment out the line `#define USE_WIFI_WEBINTERFACE` in the `src/configuration.h` file.

## Display

A 0.96" I2C OLED display can be used to show status information of the connected open cnc shield 2 or coldend. The display can be configured to show the status of the open cnc shield 2, the coldend or both.
Just change the value in the webinterface on the `Edit Configuration` tab.

### Default display mode

<img src="docs/assets/display_default.png" width="300" />

In this mode the display will automatically adjust. The picture shows the display state if the open cnc shield 2 is connected and the coldend is also connected. If there are no functions defined for the coldend in the input configuration, the display will switch to the open cnc shield 2 only mode. Vice-Versa if there are no open cnc shield 2 funtions defined in the input configuration, the display will switch to the coldend only mode.

### Open CNC Shield 2 only mode

<img src="docs/assets/display_ocs2_only.png" width="300" />

This mode uses the same design as the original open cnc shield 2 display.

### ColdEnd only mode

<img src="docs/assets/display_coldend_only.png" width="300" />

This mode uses the same design as the original coldend display.

## Input Mapping

### Default

| PCB Input      | Function       |
| -------------- | -------------- |
| Joystick X     | Joystick X     |
| Joystick Y     | Joystick Y     |
| Joystick Z     | Joystick Z     |
| Feedrate       | Feedrate       |
| Rotation Speed | Rotation Speed |
| OK             | OK Button      |
| Autosquare     | Autosquare     |
| Motor Start    | Motor Start    |
| Programm Start | Programm Start |
| Axis X Select  | Axis X Select  |
| Axis Y Select  | Axis Y Select  |
| Axis Z Select  | Axis Z Select  |
| Button 1       | ENA            |
| Button 2       | NONE           |
| Button 3       | NONE           |
| Button 4       | Menu           |

## Recommendation for ColdEnd Usage

| PCB Input      | Function            |
| -------------- | ------------------- |
| Joystick X     | Joystick X          |
| Joystick Y     | Joystick Y          |
| Joystick Z     | Joystick Z          |
| Feedrate       | Feedrate            |
| Rotation Speed | Rotation Speed      |
| OK             | OK Button           |
| Autosquare     | Autosquare          |
| Motor Start    | Motor Start         |
| Programm Start | ColdEnd Poti Mist   |
| Axis X Select  | Programm Start      |
| Axis Y Select  | None                |
| Axis Z Select  | None                |
| Button 1       | ENA                 |
| Button 2       | ColdEnd Button Fast |
| Button 3       | CodlEnd Button Mist |
| Button 4       | ColdEnd Button Air  |

Note: I dont use the ColdEnd Poti Spit function, because there are not enough analog inputs and I dont want to loose one of the other analog functions. But also, the Spit function is not really needed, as I set it once on the ColdEnd itself and then never change it again.

## Menu Button

The menu button can be used to start the wifi (hotspot or connection to the configured network) and webinterface manually. This should be used if the webinterface is disabled in the configuration.

## To be done

# Changelog

## 2.1.0
- Added possibility to connect to an existing WiFi network (station mode) instead of opening a hotspot, with hotspot fallback and mDNS
- Added firmware updates over WiFi (OTA) via webinterface (`/ota`) and PlatformIO (`ESP32-Panel-OTA` environment)
- ESP-NOW: if the OCS2/ColdEnd32 does not answer, only a probe message per second is sent instead of the full rate
- Fixed a crash when the OCS2 reports that the panel is ignored
- Added WiFi diagnostics page `http://<panel>/diag` (connection events with disconnect reasons, reset reason, memory)
- Updated the web libraries (ESPUI 2.3.0, ESP32Async ESPAsyncWebServer 3.12.1 / AsyncTCP, ArduinoJson 7). Fixes the webinterface loading only partially and the network hanging after some time
- Reduced RAM usage by ~50 kB (one task for all inputs instead of one task per input, input function names stored only once, shorter select option values) - the webinterface needs this memory when the browser opens several connections at once
- Added optional password for the hotspot and optional login for the webinterface, configured in the webinterface (recovery: hold the menu button while powering on)
- Firmware files for updates that keep the configuration; the web flash tool asks whether the device should be erased
- Modern look for the webinterface (light/dark mode following the device setting, settings shown as a list) and a confirmation before "Reset to defaults" and "Remove passwords"
- Menu (burger) top right with firmware update, settings backup, diagnostics, "Save & Restart" and "Reset to defaults"; title bar "OCS2 Panel · <hostname>"
- Default hostname is now `OCS2-Panel` (`http://ocs2-panel.local`), the login window and the settings file say "OCS2 Panel"
- Settings backup: export/import of all settings as JSON file (`/config`, passwords are not exported); the key of each setting is shown below it in the webinterface

## 2.0.3
- Added Firmware flash tool 
- Added wireless ID to the webinterface configuration

## 2.0.2

- Added serial communication over RJ45
- Added webinterface config option to control the communication
  - automatic: automatically switch between WiFi and Serial communication. While serial has a higher priority. If serial connection is established, the WiFi connection is closed.
  - wifi only
  - serial only

## 2.0.1

- Added webinterface config option to disable the webinterface
- Used menu button to start the webinterface manually
- Added exponential filter for analog inputs, this should reduce the jittering of the analog inputs

## 2.0.0

- Added WiFi webinterface
  - Configure the ESP32 via webinterface
  - See the status of all inputs
  - See the status of the connected ocs2
  - See the status of the connected coldend
- Added ColdEnd support [ColdEnd32 Fork with WiFi functionalities](https://github.com/timo1235/ColdEND32-WiFi)
- Added display modes
  - Use display for coldend only
  - Use display for ocs2 only
  - Use display for both
- Added clang-format file for automatic formatting
- Made configuration of inputs dynamically, so you can use any input for any function, as long as the input supports that(analog/digital) inputs
- Added all analog functions for the calibration process, which includes coldend mist poti and coldend spit poti
- Removed menu button function since the configuration is now made in the webinterface

## 1.0.0

- initial release
