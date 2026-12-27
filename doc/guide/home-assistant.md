<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Home Assistant

Needs [MQTT](mqtt.md): discovery and states are MQTT messages.
Normative discovery contract: [`doc/api.md`](../api.md).

## Configuration

- Configuration page, section **Home Assistant**: **Enabled**
  (`haEnabled`).
- Configuration page, section **General**: **Thing Name** (`thingName`,
  default `esp-eBus`) — shown as the HA device name.
- Broker configured and reachable ([MQTT](mqtt.md)).

## How it works

On MQTT connect the adapter publishes discovery configs to
`homeassistant/<component>/ebus<id>/<object_id>/config` per command
field that carries an `ha_profile` — sensors, numbers, switches,
selects, binary sensors (one per bit of a `bits` field). States and
commands flow through the regular MQTT topics ([MQTT](mqtt.md));
Home Assistant picks them up from there.

- Device identifier: `ebus<unique-id>` groups all entities of one
  adapter into a single HA device.
- Only fields with a non-empty `ha_profile` are exposed — the rest
  stay MQTT-only. `ha_profile` is set per field in the command JSON —
  see [`doc/command-schema.md`](../command-schema.md).
- Writable entities (`number`/`switch`/`select`) publish commands to
  `set/<key>` — the same direct-write path as manual MQTT writes.
- **Multi-field commands appear as read-only sensors**: a scalar HA
  command can never carry the full multi-field object payload, so the
  writable component is replaced by a sensor and its old retained
  discovery config is cleared. Write multi-field values from the
  [web UI](web-ui.md), HTTP, MQTT `set/`/`request`, or cron
  ([`doc/api.md`](../api.md)).
- Discovery re-publishes on every (re)connect, so HA picks up
  restarted adapters automatically.

## Requirements

1. MQTT enabled + connected ([MQTT](mqtt.md)).
2. HA enabled in config (`haEnabled`).
3. Home Assistant's MQTT integration with discovery subscribed to
   `homeassistant/#` (default).
4. Commands with `ha_profile` set — otherwise there is simply nothing
   to discover.
