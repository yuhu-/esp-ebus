<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Documentation

Two kinds of documents live here:

- **Normative** — ship with the code and change in lockstep with the
  behavior they describe.
- **Guides** ([`guide/`](guide/)) — narrative walkthroughs; useful but
  may lag behind the code.

## Normative

| Document | Covers |
|---|---|
| [`api.md`](api.md) | Runtime contract: HTTP endpoints, MQTT topics and payload modes, TCP listeners (3333–3336), cron, Home Assistant discovery, write contract. |
| [`command-schema.md`](command-schema.md) | Command JSON: top-level keys, input forms, frame/NN construction, `fields[]`, limits, examples. |
| [`commands.md`](commands.md) | Curl-level recipes: firmware update, command upload, reads, writes, raw telegrams, scans, restart. |
| [`datatype_mapping.md`](datatype_mapping.md) | eBUS data types ↔ app data profiles ↔ sentinel/rendering rules. |
| [`command_flow.md`](command_flow.md) | App ↔ library split: enqueue paths, mechanism-vs-policy ownership, known seams. |
| [`weishaupt-writes.md`](weishaupt-writes.md) | Optional Weishaupt 5023 parameter-write encoding. |

## Guides

| Document | Covers |
|---|---|
| [`guide/quickstart.md`](guide/quickstart.md) | Wiring, input-level adjustment, WiFi setup, first traffic check. |
| [`guide/configuration.md`](guide/configuration.md) | All Configuration-page sections (shared + bus) and factory reset. |
| [`guide/firmware.md`](guide/firmware.md) | Firmware overview: roles, listeners, ebusd over WiFi, channel rule, SNTP, first-boot checklist. |
| [`guide/web-ui.md`](guide/web-ui.md) | Web UI views, cron rules, raw telegram pass-through, workflows. |
| [`guide/mqtt.md`](guide/mqtt.md) | MQTT configuration, topics, payload modes, write behavior notes. |
| [`guide/home-assistant.md`](guide/home-assistant.md) | Home Assistant discovery setup and entity rules (needs MQTT). |
| [`guide/first-boot.md`](guide/first-boot.md) | Fresh-device walkthrough; reading Metrics, heap, MQTT, and log counters. |
| [`guide/troubleshooting.md`](guide/troubleshooting.md) | Symptom Q&A (LEDs, wiring, power) and support-dump instructions. |
| [`guide/upgrading.md`](guide/upgrading.md) | OTA (web UI, PlatformIO, espota), web flasher, standalone flasher, legacy procedures. |
| [`guide/hardware.md`](guide/hardware.md) | Hardware revisions: firmware file, RESET_PIN, per-revision changes. |
| [`guide/faq.md`](guide/faq.md) | Frequently asked questions. |
| [`guide/burn-version.md`](guide/burn-version.md) | Reference transcript: burning the hardware-version eFuses. |
