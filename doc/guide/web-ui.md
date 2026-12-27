<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# HTTP & web UI

Human channel: verify setup, inspect the bus, and manage commands.
This page describes views and workflows — a narrative guide, not the
contract: curl-level recipes are in [`doc/commands.md`](../commands.md),
the normative request/response contract in [`doc/api.md`](../api.md).

## Views

- **Values** — decoded values with ages. *Read* forces a physical
  re-poll of one command; writable commands (non-empty write id — see
  [`doc/command-schema.md`](../command-schema.md)) offer *Write*. Ages
  must stay within one poll cycle. The write dialog gathers all
  editable fields of a multi-field command into one payload — writes
  are always one-shot and complete (`doc/api.md`).
- **Logs** — recent telegrams as `master / slave` hex lines plus
  decode notes. Tail buffer, not an archive: high line rates overwrite
  old entries.
- **Metrics** — bus/library counters (messages, errors, arbitration,
  queue drops) plus heap and task tables. First stop when something
  behaves oddly (see [first boot & troubleshooting](first-boot.md)).
- **Devices** — seen bus participants with frequencies; bus scan
  buttons for discovery.
- **Commands** — inspect the installed command set. A command is a
  match rule plus decoders (`read_cmd` recognizes a telegram, `fields`
  decode its data bytes into named values); the JSON walkthrough,
  keys, and examples ship with the code in
  [`doc/command-schema.md`](../command-schema.md), upload recipes in
  [`doc/commands.md`](../commands.md). Polling itself is scheduled
  inside the library by each command's interval.
- **Cron** — time-of-day write rules (see below).
- **Config** — all configuration sections: [configuration](configuration.md)
  (shared + bus), [MQTT](mqtt.md), [Home Assistant](home-assistant.md),
  SNTP (see the [Time section](firmware.md#time-sntp) of the firmware
  guide). Saving stages values; *Restart to Apply Changes* activates
  them. Passwords are never served back — empty means keep.
- **Upgrade** — firmware upload and status
  ([upgrading](upgrading.md)).

## Cron rules

Cron fires **writes** on wall-clock schedules — the complement to
interval polling (which only reads). Each rule names a command that
must be writable; the value is encoded and validated exactly like an
HTTP/MQTT write (garbage is rejected, never sent). `value` may be a
scalar (single-field commands) or a JSON object (multi-field) — same
write contract as everywhere else (`doc/api.md`). The normative rule
schema is in [`doc/api.md`](../api.md#cron).

```json
[
  {
    "id": "night-dhw",
    "schedule": "0 23 * * *",
    "command_key": "06",
    "enabled": true,
    "value": 48
  }
]
```

- `schedule`: standard 5-field cron (`minute hour day month weekday`,
  ranges and steps supported). Evaluated in **local time** — SNTP +
  timezone must be correct (see the
  [Time section](firmware.md#time-sntp)), else rules fire at the wrong
  hour silently.
- `command_key` must exist and be writable; otherwise the rule errors
  at fire time.
- `enabled: false` parks a rule without deleting it.
- At most once per minute per rule; max 32 rules. Persisted in
  LittleFS alongside commands.

## Raw telegram pass-through

For an ad-hoc transaction that is not represented in the command store,
send a raw-telegram request over HTTP or MQTT. The adapter supplies its
own source address (`QQ`), generates the CRC, and handles bus
arbitration; HTTP waits for the matching transaction result rather than
returning only an enqueue acknowledgment. Envelope, validation rules,
and error codes: [`doc/api.md`](../api.md#post-apiv1apptelegramsend).

The same capability is available asynchronously over MQTT
(`telegram/send` → `telegram/received`; see [MQTT](mqtt.md)).

## Workflows

- **Verify a new command:** install it, watch Logs for the raw
  telegram, then Values for the decoded result and its age.
- **Write a value:** Values view or HTTP write; needs a writable
  command. Payload rules (scalar vs object): `doc/api.md`.
- **Send a raw telegram:** use the pass-through above for a one-off bus
  transaction that has no installed command definition.
- **Diagnose:** Metrics counters first
  ([first boot & troubleshooting](first-boot.md)), Logs second.
- **Update firmware:** see [Upgrading](upgrading.md).
