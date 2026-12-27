<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Troubleshooting

## The adapter seems dead, no LED shines or blinks.

The ebus wires are reversed, try switching the wires. Don't worry, it
has a protection against reversing.

## The ebus logs shows `[bus error] device status: unexpected enhanced byte 2`

See the [quickstart](quickstart.md) to find the correct device
configuration options.

## I often see messages like: `ERR: arbitration lost`, `signal lost`, `signal acquired`

It's possible that the adapter has a poor WiFi reception so it has to
resend messages and the latency increases. Try to improve the signal by
moving the adapter closer to the WiFi AP. You can also try to increase
the ebusd latency parameter to e.g. `--latency=200` (milliseconds).

## The adapter is loosing connectivity, breaking other ebus components communication, D7 is blinking, WiFi is disappearing after connecting, devices on the bus show error status or other intermittent failures.

It's possible that ebus doesn't have enough power to supply the adapter
together with all other connected devices. You probably need to power
the adapter from an external supply. For the most recent version it is
via USB-C connector and a standard USB power supply. To switch to that
source you also need to remove jumper between VBUS-VCC pins on J4
header. For older versions consult the
[hardware revisions](hardware.md) for details.

## Nothing helps. I need support.

Open the Status page and press **Download dump** (or run
`./tools/dump_endpoints.sh <device-ip>` headless). Attach the resulting
`ebus_dump_*.json` to the issue — it contains health, metrics, devices,
values, logs, and config in one file, with valid CPU readings.

For reading the bus side, also see [first boot & troubleshooting](first-boot.md)
(how to interpret Metrics, heap, and log counters).
