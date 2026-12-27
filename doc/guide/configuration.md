<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Configuration

Settings of the web UI **Configuration** page. Saving stages values;
*Restart to Apply Changes* activates them. Passwords are never served
back — empty means keep. (WiFi, General, and Connection are also set
during the captive-portal setup — see [quickstart](quickstart.md).)

## Shared sections

- **WiFi Credentials** — SSID, password, optional BSSID, with a network
  scanner. First setup via captive portal: see [quickstart](quickstart.md).
- **General** — Thing Name (used as the Home Assistant device name),
  AP mode password.
- **Connection** — optional static IP (address, gateway, netmask,
  DNS 1/2); DHCP by default.
- **HTTP** — custom response headers, one per line (`Name: Value`).

Firmware-specific sections: bus fields below, [MQTT](mqtt.md),
[Home Assistant](home-assistant.md), SNTP (see the
[Time section](firmware.md#time-sntp) of the firmware guide).

## Bus

### PWM (`pwmValue`)

Drive strength of the transmit circuit. Range 1–255, default 130.
Hardware-dependent; change only if telegrams you send are garbled while
received ones are clean (and rule out wiring first).

### Address (`ebusAddress`)

Own participant address on the bus (hex, e.g. `30`). Default `ff`.
`ff` is reserved for service devices — set an address suitable for your
environment that no other device uses. Duplicate addresses corrupt
arbitration for both parties.

### Bus Window (`busWindow`, µs)

Length of the arbitration window after SYN. Range 4250–4500, default
4250. Protocol-defined timing — leave at default unless you know exactly
why you are changing it.

### Bus Offset (`busOffset`, µs)

Sampling offset inside the bit time. Range 0–200, default 100. Same
advice as window: defaults are correct for standard hardware.

### Startup & responses

- **Inquiry Of Existence** (`systemInquiry`, default off) — broadcast
  our own inquiry at startup ("who is there").
- **Send Response** (`systemResponse`, default on) — answer other
  participants' inquiries of existence with a sign-of-life response.
  Turning this off does not disable the adapter's own polling or writes.
- **Scan On Startup** (`scanOnStartPrm`, default off) — actively scan
  the bus for devices at boot. Useful for initial discovery; leave off
  in daily operation to keep the bus quiet.

## Factory reset

Wipes stored configuration in NVS (WiFi, bus, MQTT, and other settings).
Commands are stored separately in LittleFS and are not removed by a
factory reset; wipe them separately if needed.

1. Look up RESET_PIN for your adapter — see
   [hardware revisions](hardware.md). Note: the pin changed across
   software versions; if the documented value doesn't work, try
   ESP-RX/FROM-EBUS.
2. Disconnect the device from the bus.
3. Bridge RESET_PIN to GND with a wire.
4. Reconnect the device to the bus.
5. Wait 5 seconds.
6. Remove the wire.
