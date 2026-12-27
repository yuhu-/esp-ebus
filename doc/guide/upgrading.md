<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Upgrading

> **Legacy note:** ESP8266-based adapters (HW v4.1 and older) are no
> longer supported. Their procedures below are archived as-is for
> adapters still in the field; current hardware (ESP32-C3, HW v5.0+)
> uses the web interface, OTA, or USB paths.

There are the following options:
- over the network (OTA)
  - [using web interface](#web-interface)
    - easiest
  - [using platform.io](#platformio)
    - heavier option - it will compile the firmware from source code and upload using internal tooling
  - [using espota.py](#espotapy)
    - lightweight - just needs OTA script and precompiled firmware file
- physically using a serial port
  - [using web flasher](#web-flasher)
    - recommended
  - [using standalone flasher](#standalone-flasher)
    - in case your web browser doesn't support it

Pick the firmware file for your board revision — see
[hardware revisions](hardware.md).

## web interface
- open web interface of the device by IP or on: http://esp-ebus.local
- find the update link
- upload correct firmware file (see hardware revisions) - use version WITHOUT `fullflash` keyword
- click `Update` button
- wait for restart, reconnect to adapter and configure WiFi if not connected automatically
- in case you cannot open web interface, [reset device](configuration.md#factory-reset) to access it

## platform.io
- clone this repository using git
- `pip3 install platformio`
- check for correct firmware file (see hardware revisions)
- inside the project folder run:
  - for firmware-HW_v5.x.bin: `pio run -e esp32-c3-ota -t upload`

## espota.py
- you need python installed in your computer
- use the [`tools/espota.py`](../../tools/espota.py) script from this repository
- download firmware according to your hardware version from the
  [releases page](https://github.com/esp-ebus/esp-ebus-firmware/releases)
- use port number 3232 for esp32-c3 (HW from v5.0 up)
- to upgrade, run:
```
$ python3 tools/espota.py -i esp-ebus.local -f <FIRMWARE_FILE_NAME> -p 3232 -r -d
16:33:23 [DEBUG]: Options: {'esp_ip': 'esp-ebus.local', 'host_ip': '0.0.0.0', 'esp_port': 3232, 'host_port': 47056, 'auth': '', 'image': 'firmware.bin', 'spiffs': False, 'debug': True, 'progress': True}
16:33:23 [INFO]: Starting on 0.0.0.0:47056
16:33:23 [INFO]: Upload size: 380320
16:33:23 [INFO]: Sending invitation to: esp-ebus.local
16:33:23 [INFO]: Waiting for device...
Uploading: [============================================================] 100% Done...

16:33:30 [INFO]: Waiting for result...
16:33:31 [INFO]: Result: OK
```

## web flasher
 - for HW v5.0+ - this version has built-in USB serial interface
 - connecting:
   - use appropriate USB cable to connect adapter to your computer
     - some LEDs should light up
     - if not, try to use USB-A - USB-C cable
   - you should see a new serial port in your system
     - in case the adapter is not detected, connect PROG and GND pins with a wire before connecting to USB
 - open https://esp-ebus.github.io/
  - detect your adapter
  - select a firmware
  - click Install
  - disconnect and reconnect the adapter


## standalone flasher
 - download `firmware-fullflash-*` firmware from the
   [releases page](https://github.com/esp-ebus/esp-ebus-firmware/releases)
 - follow the connecting steps in [web flasher](#web-flasher)
 - use one of the following tools to flash the firmware to address 0x0:
   - Windows: using Flash Download Tools from https://www.espressif.com/en/support/download/other-tools
   - Linux esptool.py: `esptool.py write_flash 0x0 firmware-fullflash-*`


## upgrading over USB-TTL adaptor (before HW v5.0, legacy)
> Archived for ESP8266-based adapters still in the field. No longer
> supported.
You will need an USB-TTL adaptor (dongle) which supports 3V3 voltage levels and has 3V3 voltage output pin
- download firmware bin file from the
  [releases page](https://github.com/esp-ebus/esp-ebus-firmware/releases)
- download NodeMCU PyFlasher from https://github.com/marcelstoer/nodemcu-pyflasher/releases
- using a wire connect pins `PROG` and `TP3`
- connect your adaptor in a following way (dongle - module):
  - 3V3 <-> 3V3
  - TX  <-> ESP-RX
  - RX  <-> ESP-TX
  - GND <-> GND
- now connect the dongle to your PC - you should see two red LEDs on, blue should flash briefly and stay off (v4.0+)
- open NodeMCU PyFlasher and select your firmware file and serial port
- click Flash NodeMCU and watch the progress in Console
- if that doesn't work, connect also TP1 to 3V3 and try again
