<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# MQTT

Machine channel: the adapter pushes values, errors, and liveness.
Narrative guide — the normative topic/payload contract is
[`doc/api.md`](../api.md).

## Configuration (Configuration page, section MQTT)

- **MQTT Enabled** (`mqttEnabled`) — master switch.
- **MQTT Server** (`mqttServer`) — broker host/IP.
- **MQTT User / Password** (`mqttUser`, `mqttPass`) — credentials;
  password never shown back, empty keeps the stored one.
- **Root Topic** (`rootTopic`) — custom root; empty defaults to
  `ebus/<unique-id>/`.
- **Value Payload** (`mqttPayload`) — how values are published:
  `json_multi` (default), `json_single`, or `plain` (see below).

## Topics

Root defaults to `ebus/<unique-id>/` (unique id derived from the
device MAC); a custom root gets a trailing `/` added automatically.

Published (QoS 0, not retained unless noted):

- `values/…` — decoded values (topic layout depends on the payload
  mode, below).
- `errors` — evaluated bus errors.
- `response` — answers to `request` commands:
  `{"id":…,"status":…}`.
- `telegram/received` — failure or completed raw-telegram transaction
  envelope; not retained.
- `state` — slim telemetry every 10 s (uptime, version, heap, bus
  health).
- `available` — retained `{"value":"online"}` on connect; broker
  last-will `{"value":"offline"}` on unexpected disconnect.

Subscribed:

- `request` — JSON commands: `{"id":"read","key":…}`,
  `{"id":"write","key":…,"value":…}`, `{"id":"restart"}`.
- `telegram/send` — raw-telegram request:
  `{"hex":"ZZ PB SB NN [Data]"}`.
- `set/#` — direct write: topic suffix is the command key, payload is
  the value.

## Value payloads and payload modes

Topic names are lowercased. `mqttPayload` selects how a value lands on
the topics — `json_multi` (default), `json_single`, or `plain`,
including how `bits` fields expand; the full matrix with examples is
normative in [`doc/api.md`](../api.md#value-payload-modes-mqttpayload).

## Writing

Both write paths accept a **scalar** (single-field commands) or a
**JSON object** (multi-field commands) — `set/<key>` takes the value
payload directly, `request` wraps it as
`{"id":"write","key":…,"value":…}`. Incomplete or invalid payloads are
rejected before anything reaches the bus (`doc/api.md`). Writable
commands only; failures on `set/` are logged, `request` answers on
`response`. A full bus queue rejects the write the same way (`request`
answers `Unable to queue write command`, `set/` logs it) — nothing is
sent, and a newer write for the same key supersedes an earlier pending
one.

## Behavior notes

- **Connect gating:** value messages (`Data`/`Update`/`Error`) are only
  queued while connected — like Home Assistant hooks, silently skipped
  otherwise. They refresh on the next poll cycle, so nothing is lost
  beyond seconds of staleness. This keeps `publish_failed` clean
  across reconnects.
- **Read forces a poll:** a `read` request enqueues an immediate bus
  read (a newer read supersedes a pending one) — the current value is
  re-published right away and the fresh value follows on `values/…`
  once the read completes. Passive commands and a full bus queue answer
  with the error on `response`.
- **Post-write readback:** when a write completes on the bus, the
  adapter re-reads the command so the next published value reflects
  the actual bus state.
- **Raw telegram transaction:** publish the request frame to
  `<root>telegram/send`. Accepted requests publish their transaction
  result asynchronously to `<root>telegram/received`; invalid frames
  and queue saturation publish a failure envelope there. The result
  includes a generated `session_id`. Messages are QoS 0 and not
  retained, so disconnects or a full outgoing queue can drop a result.
  Pending results cleared on disconnect are counted and logged as
  dropped telegram responses.
  Envelope and error details: [`doc/api.md`](../api.md).
