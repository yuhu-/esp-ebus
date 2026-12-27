<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Firmware

The firmware lets the adapter operate independently as an eBUS
participant — no external control software like ebusd is needed.
External eBUS clients such as ebusd are still supported; they are
optional and can connect to the byte-stream TCP ports (see
[Talking ebusd to the adapter](#talking-ebusd-to-the-adapter) below).
It plays two roles on the bus:

- **Passive listener** — observes all bus traffic, matches telegrams
  against the command store, and decodes known ones into values
  (published via MQTT, readable via HTTP).
- **Active master** — participates under its own eBUS address: sends
  cyclic polls (asks devices for values), writes (sets values), and
  scans (device identification), arbitrating for the bus like any
  physical device.

**To clarify: there is no automatic configuration like in ebusd.**
Commands must be installed into the internal command store before their
results are evaluated, published via MQTT, or readable via HTTP.

This firmware is powered by the ebus library:
[C++ library for eBUS communication](https://github.com/yuhu-/ebus).

The byte-stream TCP listeners on ports 3333–3335 are provided by the
eBUS library's `ClientManager`. A separate Controller-owned
`TelegramClient` listener on port 3336 accepts `ZZ PB SB NN [Data]`
hex lines, enqueues them through the library Scheduler, and returns a
JSON result for each completed request; the adapter supplies its source
address and generates the CRC. This request/response socket is not a
`ClientManager` bridge protocol. The full contract for both listener
families is in [`doc/api.md`](../api.md).

The HTTP/web UI and MQTT interfaces are separate application APIs. In
addition to decoded values and commands, HTTP and MQTT support raw
telegram pass-through (see [HTTP & web UI](web-ui.md),
[MQTT](mqtt.md), and the repository's [`doc/api.md`](../api.md)
contract).

## Talking ebusd to the adapter

ebusd connects as a plain TCP client to the byte-stream ports — the
same device strings as always:

| Port | ebusd `-d` option | Use |
| ---- | ----------------- | --- |
| 3333 | `-d <device-ip>:3333` | Raw byte bridge, read + write. |
| 3334 | `-d <device-ip>:3334` | Listen-only byte pipe (everything sent here is discarded). |
| 3335 | `-d enh:<device-ip>:3335` | Enhanced (binary) protocol. |
| 3335 | `-d ens:<device-ip>:3335` | Enhanced send path (as tested). |

### Timing over WiFi (important)

WLAN adds roughly 12–18 ms per symbol and ~90 ms QQ-to-grant, so
ebusd's LAN defaults time out early. Verified working:

```bash
ebusd -d ens:<device-ip>:3335 \
  --acquiretimeout=100 \
  --latency=200 \
  --receivetimeout=50 \
  --configpath <ebusd-configuration>/en \
  --scanconfig=08
```

These values give it room (`acquire` 100 ms, `latency` 200 ms,
`receive` 50 ms) without masking real failures. All three are
milliseconds.

## Channel rule

- Machine data → **MQTT push** (values, errors, discovery).
- Human/debug → **HTTP pull** (health, metrics, logs, values).
- Exceptions: the web UI composes views from HTTP, and liveness
  (online/offline) is announced on both channels; raw telegram
  requests are supported over HTTP and MQTT.

## Time (SNTP)

Wall clock comes from SNTP (Configuration page, section **SNTP**):
**Enabled** (`sntpEnabled`), **Server** (`sntpServer`, default
`pool.ntp.org`), **Timezone** (`sntpTimezone`, default `UTC0`).
It drives console timestamps (ebusd-comparable), tap correlation, and
cron wall-clock schedules. Unsynced, timestamps fall back to
boot-relative `[+s.ms]` — values and polling are unaffected.

## First boot checklist

Condensed path — the full walkthrough with diagnostics is
[first boot & troubleshooting](first-boot.md):

1. Flash, then open the web UI and check the **Bus** section. The
   default address is `ff`; set one suitable for your environment
   (e.g. `30` — `ff` is reserved for service devices). Leave scan on
   startup **off** unless you need it.
2. Install a command set (via HTTP upload or MQTT), matching
   your devices (any filename — `commands.json` is just an example).
3. Watch **Logs**: valid telegrams appear as `master / slave` hex lines.
4. Watch **Values**: ages should stay within one poll cycle.
5. Set up MQTT if you want pushes and Home Assistant discovery.

## Guides

- [Quickstart](quickstart.md) — wiring, WiFi, first reachability.
- [Configuration](configuration.md) — all Configuration-page sections
  and factory reset.
- [eBUS configuration](configuration.md#bus) — bus fields (address,
  PWM, timing).
- [HTTP & web UI](web-ui.md) — views, workflows, cron rules.
- [MQTT](mqtt.md) — topics, payload modes, behavior notes.
- [Home Assistant](home-assistant.md) — discovery setup (needs MQTT).
- [First boot & troubleshooting](first-boot.md) — walkthrough and
  reading metrics.
- [Troubleshooting](troubleshooting.md) — symptom Q&A.
- [Upgrading](upgrading.md) — OTA and USB flash paths.
- [Hardware revisions](hardware.md) — firmware file and RESET_PIN per
  board revision.
- [FAQ](faq.md)

## Reference (ships with code)

Versioned with the code they document:

- [`doc/commands.md`](../commands.md) — curl-level recipes (upload,
  read, write, …).
- [`doc/command-schema.md`](../command-schema.md) — command JSON
  normative reference (keys, frame/NN rules, limits).
- [`doc/api.md`](../api.md) — runtime contract (HTTP/MQTT/cron and
  telegram payloads, MQTT topics and payload modes, Home Assistant
  discovery).
