<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Command flow — app ↔ library split

How commands and telegrams move between the esp-ebus application and
the ebus library, and which side owns what. The governing rule: **the
library owns the mechanism — how to put bytes on the wire; the app owns
the policy — what bytes mean and when to send them.** This is the
placement principle from
[`CONTRIBUTING.md`](../CONTRIBUTING.md#key-components) applied to
runtime traffic.

The ebus library is a separate repository
([`yuhu-/ebus`](https://github.com/yuhu-/ebus)). Its sources are only
present locally during development — as the gitignored `lib/ebus/`
symlink or working tree — while fresh clones and CI fetch the pinned
release instead (see
[`ebus Library Source Linking`](../CONTRIBUTING.md#ebus-library-source-linking)).
Library-side bus paths (active, passive, bridge, telegram) are
documented in the library's
[`doc/data_path.md`](https://github.com/yuhu-/ebus/blob/master/doc/data_path.md).

## Enqueue paths

Every path that puts a telegram on the bus follows the same rule:

| Path | App (policy) | Library (mechanism) |
|---|---|---|
| Internal sends (scheduler, cron) | `app.cpp` registers poll items from `Command` objects via `addPollItem()`; `Cron::tick()` calls `CommandManager::queueWrite()`, which builds the write telegram from the command's `wpbsb`/`wdx` + encoded value | `PollManager` (recurring jobs) → `Scheduler` |
| Byte-stream clients (ports 3333–3335) | — (transparent relay) | `ClientManager` bypasses the Scheduler and hits `Request` directly (library `data_path.md`, "Bridge Path") |
| MQTT / HTTP writes | `CommandManager::queueWrite()` builds `ZZ wpbsb wdx value` from the command definition | `Scheduler` |
| Raw telegram pass-through | `Telegram::enqueueHex()` parses and validates the hex payload | `Controller::enqueue()` |
| Reactive answer when scanned | `app.cpp` `setReactiveCallback()` answers `07 04` identification scans with device info | library callback (`ReactiveCallback`) |

## Data flow, end to end

```
App policy layer                          Library mechanism layer
----------------------------------------  -----------------------------
Command definition (key, pbsb/dx,         Controller::enqueue(priority, bytes)
  wpbsb/wdx, fields, interval)----------------> Scheduler (priority queue)
        |                                           |
CommandManager --addPollItem()----------------> PollManager (recurring)
        |                                           |
Cron --queueWrite() --------------------------> Scheduler
        |                                           |
Mqtt write -queueWrite()----------------------> Scheduler
        |                                           |
Http write -queueWrite()----------------------> Scheduler
        |                                           |
Raw telegram -Telegram::enqueueHex()----------> Controller::enqueue()
                                                    |
                          +-------------------------+------------------+
                          |                                            |
                    ClientManager                               TelegramClient
                (bypasses Scheduler)                             (via enqueue)
                  (ports 3333-3335)                               (port 3336)
                          |                                            |
                          +-------------------------+------------------+
                                                    |
                                            Scheduler / Request
                                                    |
                                            Handler FSM -> Bus (UART)
```

## What the library owns (mechanism)

Paths in this section are relative to the ebus library repository and
exist only in a development checkout (`lib/ebus/`).

- **Wire protocol**: UART/HAL (`platform/esp/bus_esp.cpp`), arbitration
  (`core/request.cpp`), FSM (`core/handler.cpp`), CRC/stuffing
  (`core/telegram.cpp`), SYN timing, enhanced framing.
- **Scheduling**: `Scheduler` priority queue, `PollManager` recurring jobs
  (raw bytes + `interval_ms` — no concept of "command").
- **Discovery**: `DeviceScanner`/`DeviceManager` — scans for unknown
  devices, enqueues scan telegrams. Independent of the app's command
  model.
- **External clients**: `ClientManager` (byte-stream relay, ports
  3333/3334/3335, bypasses the scheduler for ebusd compatibility) and
  `TelegramClient` (full-telegram listener, port 3336, goes through the
  normal scheduler path).
- **Datatypes**: `ebus::DataType` enum — wire semantics (layouts,
  endianness, sentinels, decode/encode).
- **Controller**: the single public API entry point. Thread-safe.

## What the app owns (policy)

- **Command model**: keys, `pbsb`/`dx`/`wpbsb`/`wdx`, fields with
  positions and profiles, intervals, passive matching, write encoding,
  persistence to LittleFS (`CommandManager`,
  [`doc/command-schema.md`](command-schema.md)).
- **Scheduling policy**: which commands to poll, at what interval, with
  what priority. The app translates `Command.interval` → `PollManager`
  items.
- **Write policy**: one-shot stateless writes, field validation, range
  checks, `ign`/`const` filler handling, supersede semantics
  ([`doc/api.md`](api.md)).
- **External interfaces**: HTTP REST API, MQTT topics and payload modes,
  HA discovery, cron rules, web UI.
- **Raw telegram pass-through**: `Telegram::parseHex`/`enqueueHex` —
  validates hex, enqueues via `Controller::enqueue()`, correlates
  results.
- **Reactive policy**: responds to identification scans (`07 04`) with
  device info when `system_response` is enabled.

## Seams worth noting (not defects)

1. **`PollManager` in the library vs command intervals in the app.** The
   library's `PollManager` stores raw byte sequences with intervals — it
   knows nothing about commands. The app translates command definitions
   into poll items. Moving `PollManager` to the app would make the
   library less reusable for other embedders; keep it in the library.
2. **`ClientManager` bypasses the Scheduler.** Byte-stream clients (ports
   3333–3335) hit the `Request` tracker directly, bypassing the priority
   queue. Deliberate for ebusd compatibility (a byte-stream bridge must
   be transparent), but an external client can therefore starve internal
   traffic. Documented in the library's `doc/data_path.md`; worth
   confirming under real hardware load during client/hardware
   verification.
3. **Two external interfaces with different paths.** `TelegramClient`
   (3336) goes through the scheduler; `ClientManager` (3333–3335)
   bypasses it. The asymmetry is intentional: full telegrams are
   high-level transactions that should respect priorities; byte streams
   are low-level relays that must be transparent.
4. **App `Telegram` wraps library `detail` functions.** `parseHex` calls
   `ebus::detail::parseTelegramRequestHex`; `enqueueHex` calls
   `Controller::enqueue`. A thin wrapper correctly placed in the app (it
   is the app's HTTP/MQTT interface), though it does mean the app depends
   on library internals (`ebus::detail::`). Acceptable for a co-developed
   library.

## Verdict

The split is correct — do not restructure. Every enqueue path follows the
mechanism-vs-policy boundary: the library decides what the protocol
means, the app decides what the product does with it. Coverage gaps in
the command generator are a separate concern (tool + library close them
together), not a sign of architectural drift.
