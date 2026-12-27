<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Firmware FAQ

This FAQ focuses on recurring eBUS adapter setup and firmware
questions. Defaults and port assignments below describe the current
firmware; older releases and different adapter revisions may behave
differently.

## Hardware and firmware

### Can I use this firmware on any ESP32 or ESP8266 board?

No. The firmware needs a supported eBUS adapter board with the required
eBUS interface circuitry. A generic ESP module cannot connect directly
to the eBUS line. Check the [hardware revisions](hardware.md) and
select a firmware image intended for that board revision.

### What are the default Wi-Fi access point credentials?

The current firmware advertises the access point as `esp-eBus`; its
default password is `ebusebus`. Connect to that network and use the web
interface to enter your home Wi-Fi credentials. The AP password can be
changed with the `apModePassword` setting. Older firmware or a
previously configured device may use a different password.

Once connected to your home network, the default hostname is
`esp-eBus.local` where mDNS is supported. Otherwise, find the adapter's
IP address in your router.

### The access point does not appear. What should I check?

Confirm that the adapter is powered and that the firmware image
matches the board revision. If it is still missing, collect the board
revision, firmware version, LED behavior, and USB serial boot log. Do
not repeatedly flash arbitrary full-flash images; recovery steps depend
on the exact hardware revision.

## Home Assistant and eBUS

### Do I need `ebusd` for Home Assistant?

Not necessarily. The adapter can publish MQTT data and Home Assistant
discovery by itself — no separate `ebusd` instance involved (see the
[README](../../README.md#smart-home-integration) and the
[Home Assistant guide](home-assistant.md)). Use `ebusd` only if you
want its integration or another byte-stream consumer on ports
3333/3335.

### Which TCP port should `ebusd` use?

The firmware exposes these byte-stream listeners:

| Port | Listener |
| --- | --- |
| `3333` | Regular |
| `3334` | Read-only |
| `3335` | Enhanced |

Match the `ebusd` connection mode to the listener you select; timing
over WiFi: see [Talking ebusd to the adapter](firmware.md#talking-ebusd-to-the-adapter).

### Wi-Fi works, but no eBUS data is visible. What does that mean?

Wi-Fi connectivity only confirms the network link. Check that the
firmware image matches the adapter, that `ebusd` is using a supported
listener, and that the board is wired according to its hardware
documentation. For help, include the adapter revision, firmware
version, boiler/controller model, selected TCP listener, and relevant
status or serial logs.

Compatibility with eBUS at the physical layer does not guarantee that
every boiler exposes the same data or commands. Available values also
depend on the appliance and, when used, the `ebusd` configuration
files.

### Is this compatible with my boiler?

The adapter is intended for eBUS systems, including many Vaillant-based
installations, but support for a particular model and its available
values cannot be guaranteed from the brand alone. Check that the
appliance has an eBUS connection and look for model-specific support
in the relevant `ebusd` configuration or firmware profile.

## Updating and troubleshooting

### How should I update the firmware?

Use a release image for the exact adapter hardware revision. Follow the
update method documented for that board and release; some builds
support network updates, while recovery may require USB. Start at the
[releases page](https://github.com/esp-ebus/esp-ebus-firmware/releases)
and see [Upgrading](upgrading.md) for the current OTA examples.

Do not use a full-flash image for a different hardware family. If an
update fails, keep the complete flashing log and boot log and confirm
the board revision before trying recovery steps.

### What information should I include when asking for support?

Include the adapter hardware revision, firmware version, boiler/controller
model, what you expected and happened, the LED behavior, the network
address or selected TCP listener (if relevant), and a short status or
serial log. For bus-side diagnostics, attach a
[Status-page dump](troubleshooting.md). Remove Wi-Fi passwords, MQTT
credentials, and other secrets before sharing logs.

> **Electrical warning:** Never connect an external power supply to the
> eBUS terminals. Follow the adapter's hardware-specific power and
> wiring instructions; incorrect power can damage the transmit circuit.
