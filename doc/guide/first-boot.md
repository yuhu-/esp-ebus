<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# First boot & troubleshooting

Walkthrough for a fresh device. Assumes the
[bus address is set](configuration.md#address-ebusaddress) and
[commands are installed](../command-schema.md).

## First boot

0. Fresh device: follow the [quickstart](quickstart.md) for wiring,
   captive-portal WiFi setup, and first reachability
   (`esp-ebus.local`).
1. Flash the firmware, then open the web UI. Set the eBUS address
   ([configuration](configuration.md#address-ebusaddress)), restart.
2. Install the command set for your devices
   ([`doc/command-schema.md`](../command-schema.md), recipes in
   [`doc/commands.md`](../commands.md)).
3. Open **Logs**: valid telegrams appear as `master / slave` hex lines.
   No lines at all → check wiring and address (duplicate addresses can
   disrupt arbitration and communication).
4. Open **Values**: every value's age should stay within one poll cycle.
   Stale ages → the poll isn't winning arbitration or the device doesn't
   answer; check **Metrics** (`bus_request_blocked`, `lost_total`).
5. Set up [MQTT](mqtt.md) for pushes and
   [Home Assistant](home-assistant.md) if wanted.

## Reading Metrics

- **Resets ≈ bus conflicts** (arbitration lost, timing contention).
  Occasional resets under load are normal.
- **Errors ≈ malformed messages.** The active error counters should be
  zero; persistent errors point at wiring, duplicate addresses, or wrong
  timing settings ([configuration](configuration.md#bus)).
- **`bus_request_blocked`** counts polls deferred because the bus was
  busy — high values with zero errors mean a lively bus, not a broken
  one.
- **`resync_drops`** (SYN re-alignment) are routine noise on a busy bus
  as long as errors stay zero.

## Heap

- **`free`** is current pressure; **`min`** is the all-time watermark —
  one bad moment (e.g. WiFi/MQTT reconnect) depresses it permanently.
  Judge health by `free` and its trend, not by `min` alone.
- **`largest`** well below `free` means fragmentation, not a leak.

## MQTT

- **`publish_failed`** climbs while disconnected (e.g. right after boot
  before the broker connects). Value messages are only queued while
  connected — they refresh on the next poll cycle, so nothing is lost
  beyond seconds of staleness.
- **`queue_dropped`** above zero means the 8-deep outgoing queue
  overflows: the broker or link can't keep up.

## Logs

- High `ring_overwrites` / `print_drops` under load are expected — the
  log ring is a tail buffer, not an archive. For captures use a TCP
  port capture (e.g. port 3334), not serial logging.
- For a full device snapshot to attach to an issue, see
  [troubleshooting](troubleshooting.md).
