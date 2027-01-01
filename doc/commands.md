<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Device Commands

`<device-ip>` is a placeholder for the adapter address (e.g. `192.168.1.9`).
All examples target the `esp32-c3` build.

## Firmware update

```bash
# OTA update via espota
python3 tools/espota.py \
  -i <device-ip> \
  -p 3232 \
  -f .pio/build/esp32-c3/firmware.bin \
  --debug \
  --progress

# Firmware upload via HTTP
curl -X POST \
  -H "Content-Type: application/octet-stream" \
  --data-binary @.pio/build/esp32-c3/firmware.bin \
  http://<device-ip>/api/v1/upgrade/upload
```

## Command set upload

Command JSON schema: [`doc/command-schema.md`](command-schema.md).

```bash
# Command set upload (commands.json below is just an example — use your own)
curl -X POST \
  -H "Content-Type: application/json" \
  --data-binary @commands.json \
  http://<device-ip>/api/v1/app/commands/upload
```

Note: upload **merges add-only** into the existing set — it never removes
commands. Wipe first when replacing (see below). For curated sets from the
generator, prefer **Host-side command assembly** below.

## Host-side command assembly (generate → assemble → upload)

The curated workflow replaces hand-maintained `commands.json`: generate pools
from TypeSpec sources, assemble them against a device inventory, upload the
validated result. Tool setup and overlay schema:
[`ebus-config-gen` README](https://github.com/yuhu-/ebus-config-gen/blob/main/README.md).

```bash
# 1. Generate command pools (repeat per .tsp; output lands in generated/)
python3 /path/to/ebus-config-gen/generate.py src/vaillant/08.ehp.tsp

# 2. Assemble against the adapter's live device list (run a bus device scan
#    first if GET /api/v1/devices is empty), or pass --devices <capture.json>
#    with a saved inventory instead of --from-device
python3 /path/to/ebus-config-gen/assemble.py \
  --from-device http://<device-ip> \
  --pool-dir /path/to/ebus-config-gen/generated \
  --overlay overlay.json \
  --data-profiles profiles/data_profiles.json \
  --ha-profiles profiles/ha_profiles.json \
  --output commands.json

# 3. Replace the device's command set: wipe, then re-run the same assemble
#    command with --upload http://<device-ip> (add --force to re-write
#    existing outputs — upload persists immediately: load + save + HA republish)
curl -X POST http://<device-ip>/api/v1/app/commands/wipe
python3 /path/to/ebus-config-gen/assemble.py ... --upload http://<device-ip> --force

# 4. Verify: count, health, and persistence across a restart
curl http://<device-ip>/api/v1/app/commands
curl http://<device-ip>/api/v1/health
curl -X POST http://<device-ip>/restart
```

Alongside `commands.json`, the assembler writes `selection.json` (kept and
rejected candidates with reasons, condition evidence) and `manifest.json`
(input hashes, resource usage vs firmware limits) — the audit trail for
"which commands were selected and why". The overlay is the only hand-maintained
file: `include`/`exclude` keys, `interval`, `master`, `ha_profile`,
`min`/`max`, custom commands, runtime `params`. `_device` metadata and
`@condition` are tool-side inputs only — the ESP32 receives the single flat
`commands.json`.

## Health + diagnostics (GET)

```bash
curl http://<device-ip>/api/v1/health
curl http://<device-ip>/api/v1/metrics
curl http://<device-ip>/api/v1/system/heap
curl http://<device-ip>/api/v1/system/tasks
curl http://<device-ip>/api/v1/devices
curl http://<device-ip>/api/v1/app/values
curl http://<device-ip>/api/v1/app/logs
```

## Force a poll (POST, JSON)

Enqueues an immediate bus read for the key; the fresh value is
published when the read completes. Errors: `400` (malformed body or
passive command), `404` unknown key, `503` bus queue full.

```bash
curl -X POST \
  -H "Content-Type: application/json" \
  -d '{"key":"01"}' \
  http://<device-ip>/api/v1/app/values/read
```

## Write a value (POST, JSON)

Scalar `value` for single-field commands, object `value` for
multi-field ones (all non-`ign` fields required; `ign`/`ign_*` fillers
auto-pad with 0). Full rules: [`doc/api.md`](api.md). Command schema:
[`doc/command-schema.md`](command-schema.md). `503` means the bus queue
is full — nothing was sent; a newer write for the same key supersedes
an earlier pending one.

```bash
# single-field
curl -X POST \
  -H "Content-Type: application/json" \
  -d '{"key":"42","value":55}' \
  http://<device-ip>/api/v1/app/values/write

# multi-field — one-shot full payload, never a partial update
curl -X POST \
  -H "Content-Type: application/json" \
  -d '{"key":"42","value":{"value":55}}' \
  http://<device-ip>/api/v1/app/values/write
```

## Send a raw telegram

The HTTP and MQTT forms accept `ZZ PB SB NN [Data]`; the adapter supplies
its own source address and generates the CRC. HTTP waits for the transaction
result; MQTT publishes it asynchronously to `telegram/received`. Full contract:
[`doc/api.md`](api.md#post-apiv1apptelegramsend).

```bash
curl -X POST \
  -H "Content-Type: application/json" \
  -d '{"hex":"15 07 04 00"}' \
  http://<device-ip>/api/v1/app/telegram/send

# MQTT: run the subscriber in one terminal (replace <unique-id> and broker)
mosquitto_sub -h <broker> -t 'ebus/<unique-id>/telegram/received'
```

In another terminal, publish a telegram:

```bash
mosquitto_pub -h <broker> -t 'ebus/<unique-id>/telegram/send' \
  -m '{"hex":"15 07 04 00"}'

# Direct TCP transaction client (library listener, port 3336)
python3 lib/ebus/tools/telegram_client.py \
  --host <device-ip> "15 07 04 00"
```

The TCP form speaks newline-delimited hex directly to the library
listener on port 3336 (up to 4 concurrent connections). Full framing
and response contract: [`doc/api.md`](api.md#tcp-full-telegram-listener-port-3336).

## Bus device scan (POST, empty body)

```bash
curl -X POST \
  http://<device-ip>/api/v1/devices/scan
```

## Breaker + metrics reset (POST, empty body)

```bash
curl -X POST \
  http://<device-ip>/api/v1/metrics/breaker/reset

curl -X POST \
  http://<device-ip>/api/v1/metrics/reset
```

## WiFi scan (POST, empty body)

```bash
curl -X POST \
  http://<device-ip>/api/v1/network/wifi/scan
```

## Restart (POST, empty body)

```bash
curl -X POST \
  http://<device-ip>/restart
```
