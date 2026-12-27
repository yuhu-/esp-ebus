<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# esp-ebus

ESP-based Wi-Fi firmware for eBUS adapter hardware

**Warning: Do not power your adapter from a power supply on eBus terminals - you will burn the transmit circuit (receive may still work)!**

To get more info navigate to [wiki](https://github.com/danielkucera/esp-ebus/wiki)

`esp-ebus` is an open-source firmware for [EBUS to WiFi Adapter Module](https://danman.eu/ebus-adapter).  
It turns the adapter into a **network-connected eBUS interface** with TCP, MQTT, HTTP, and Home Assistant support — suitable for monitoring and controlling eBUS-based heating systems.

> ⚠️ **This firmware is designed to run only on supported eBUS adapter boards.**  
> It is **not** intended for bare ESP modules without the required eBUS interface circuitry.

---

## What This Project Does

- 🔌 Connects to **eBUS heating systems** (Vaillant and other eBUS-compatible HVAC equipment)
- 📡 Connects the physical eBUS line to a network over **Wi-Fi**
- 🌍 Exposes eBUS traffic over **TCP sockets** compatible with tools like `ebusd`
- 🔁 Supports full-telegram TCP transactions plus raw-telegram HTTP/MQTT
  pass-through
- 📊 Publishes data to **MQTT** for smart home integration
- 🏠 Supports **Home Assistant autodiscovery**
- ⚙️ Provides a **web interface** for configuration and diagnostics

### Firmware

The `esp32-c3` firmware is an autonomous eBUS participant: polls,
commands, MQTT/HA on-device, no external software needed. It also provides
full-telegram TCP transactions on port 3336 and raw-telegram HTTP/MQTT APIs.

Since 2026-12-27 `esp32-c3` builds the internal firmware — the former
bridge variant was removed.

Details: wiki [6. INTERNAL firmware](https://github.com/danielkucera/esp-ebus/wiki/6.-INTERNAL-firmware-current).
For current HTTP/MQTT endpoint details, use the checked-in
[`doc/api.md`](doc/api.md) contract.

---

## Build and Flash

Prebuilt firmware is available on the [releases page](https://github.com/esp-ebus/esp-ebus-firmware/releases).
The [rolling prerelease](https://github.com/esp-ebus/esp-ebus-firmware/releases/tag/rolling-release)
contains the latest successful build from `master`.

The project uses PlatformIO with the ESP-IDF framework. Install PlatformIO,
clone this repository, and run commands from the repository root.

Build the firmware:

```bash
pio run -e esp32-c3
```

To flash over a connected serial port, set `upload_port` in
`platformio.ini` if PlatformIO does not detect the port:

```bash
pio run -e esp32-c3 --target upload
```

The firmware can also be uploaded over OTA to `esp-ebus.local`:

```bash
pio run -e esp32-c3-ota --target upload
```

The additional `esp32-c3-simulation` environment enables virtual bus
simulation. For command and HTTP API examples, see
[`doc/commands.md`](doc/commands.md); the normative API contract in
[`doc/api.md`](doc/api.md) and the command JSON schema in
[`doc/command-schema.md`](doc/command-schema.md).

For local eBUS library development, `lib/ebus` may be a symlink to a separate
checkout or a copied library source tree; see [`CONTRIBUTING.md`](CONTRIBUTING.md)
for the build and dependency-pin details.

---

## Smart Home Integration

- Native **MQTT support**
- **Home Assistant autodiscovery**
- Seamless integration into existing automation setups
- Suitable for dashboards, logging, and energy optimization

---

## Required Hardware

This firmware **requires a compatible eBUS adapter board**, which provides:

- Proper **eBUS level shifting and electrical protection**
- Safe **bus power handling**
- Signal conditioning (PWM / comparator circuitry)
- Reliable physical connection to the eBUS line

Supported hardware revisions include multiple ESP32-based eBUS adapter boards maintained alongside this project.

> ❌ Flashing this firmware onto a generic ESP8266/ESP32 module **will not work**.

---

## Why Choose esp-ebus?

- ✅ Designed for **real eBUS adapter hardware**
- 🔓 Fully **open source**
- ⚡ Low-power, always-on operation
- 🔧 Standalone autonomous eBUS participant
- 🧩 Compatible with existing eBUS tools and ecosystems

---
