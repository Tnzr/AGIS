# Hardware-agnostic firmware and edge-hub architecture

Status: implementation reference for the current prototype track. Verified only by host build, host simulation, unit tests, ESP32 cross-compilation, Docker image build, and local HTTP integration; it is not field-validated or production-ready.

## Goals

- Reuse one greenhouse control core across microcontroller and Linux targets.
- Keep board-specific GPIO, sensor drivers, networking, and transport behind narrow interfaces.
- Let every greenhouse have at least one local central computing hub, with MCU nodes remaining useful when the hub or network is unavailable.
- Run the hub on inexpensive repurposed Linux hardware through Docker or directly on the host.
- Keep the project ecosystem-independent: no cloud vendor, hardware vendor, or proprietary protocol is required.

## Non-goals in this iteration

- No custom Linux distribution image yet. The current deliverable is a Docker/Linux service that can later be embedded in an image.
- No public commodity-market or crop-profitability implementation. That remains a future data product contingent on real adoption, consent, governance, regional data quality, and validation.
- No production security boundary. The hub now requires a shared bearer token, but remains LAN-only until per-node credentials, TLS, and deployment hardening are added.
- No claim of farmer-installable hardware, validated agronomic control, or field operation.

## System roles

| Role | Example hardware | Responsibility | Explicit boundary |
|---|---|---|---|
| Sensor/actuator MCU node | ESP32; Arduino-class boards for smaller nodes | Sample sensors, drive outputs through electronics, maintain local fallback control, publish telemetry, optionally receive commands | Does not need cloud or hub availability for basic local control |
| Greenhouse edge hub | Raspberry Pi 4, Raspberry Pi Zero 2 W, Jetson Nano, repurposed Linux laptop/mini PC | Ingest and persist telemetry, expose local API/dashboard, queue commands, retain operational history | Not yet hardened for internet exposure or multi-site cloud federation |
| Optional vision/AI worker | Jetson Nano, Pi 4, laptop with suitable compute | Future plant-health or contamination inference, publishing observations rather than direct unsupervised actuation | Outside this iteration; must remain separately validated |
| Web app/cloud services | Separate AGIS web app sessions | Fleet/user-facing experience, historical analytics, future market intelligence | Outside this repository slice |

## Firmware module boundaries

`firmware/core` is portable C++11 and contains no STL, Arduino, ESP32, Linux socket, GPIO, or vendor SDK dependency. Fixed-caller-buffer serialization keeps it usable on small AVR boards as well as richer targets.

- `ISensorInput`: returns temperature, humidity, and flow values with explicit validity flags.
- `IActuatorOutput`: accepts normalized pump/fan duty cycles (`0.0`–`1.0`). Board code maps those values to PWM, relays, motor drivers, or other electronics.
- `IClock`: monotonic milliseconds, allowing real-time boards and deterministic host simulation to share control behavior.
- `ICommandTransport`: publishes telemetry and fetches control commands. HTTP is implemented first because it is simple and brokerless; MQTT, serial, or another open transport can be added without changing control logic.
- `GreenhouseController`: mode handling, safety fallback, pump PID, and temperature/humidity fan control.

Board adaptations live outside the core:

- `firmware/host`: deterministic Linux simulation and edge integration client.
- `firmware/esp32`: ESP32 reference implementation using Arduino/PlatformIO interfaces.
- `firmware/arduino-uno`: networkless Arduino Uno bench-node adaptation using PWM, pulse input, and analog bench sensor inputs.
- Legacy `AGIS/`: earlier prototype, retained for reference rather than expanded as the portability layer.

## Edge-hub module boundaries

The hub is intentionally one inspectable Python service in this iteration:

1. HTTP API adapter (`/api/v1/*`).
2. Schema validation for telemetry and commands.
3. SQLite persistence (`telemetry` and `commands` tables).
4. Pending-command queue with delivery and acknowledgement states.
5. Minimal local dashboard served by the same process.

This keeps resource use low enough for small Linux hosts. If telemetry volume or site count grows, the boundaries allow migration to a brokered architecture without changing firmware control logic.

## Telemetry contract

Firmware publishes JSON with `schema: agis.telemetry.v1`:

```json
{
  "schema": "agis.telemetry.v1",
  "node_id": "greenhouse-a-esp32",
  "role": "sensor_actuator_node",
  "firmware_version": "0.1.0",
  "timestamp_ms": 5000,
  "sensors": {
    "temperature_c": 31.2,
    "humidity_percent": 67.0,
    "flow_lpm": 0.9
  },
  "actuators": {
    "pump_duty": 0.4,
    "fan_duty": 0.6
  },
  "status": {
    "mode": "auto",
    "target_flow_lpm": 1.5,
    "target_temperature_c": 28.0,
    "target_humidity_percent": 55.0,
    "actuator_output_valid": true
  }
}
```

Rules:

- Invalid or unavailable sensor channels are `null` in JSON and carry validity flags inside firmware.
- Duty cycles are normalized, not raw PWM counts, so different output hardware can share telemetry meaning.
- Node timestamps may be boot-relative milliseconds. The hub assigns its own trusted `received_at` time.
- Units are part of field names; do not send unitless ambiguous values.

## Command contract and lifecycle

Commands use `schema: agis.command.v1` and are queued per node:

```json
{
  "schema": "agis.command.v1",
  "node_id": "greenhouse-a-esp32",
  "mode": "auto",
  "target_flow_lpm": 1.2,
  "manual": {
    "pump_duty": 0.0,
    "fan_duty": 0.0
  }
}
```

Lifecycle:

1. An operator or local automation creates a command through `POST /api/v1/commands`.
2. The hub stores it as `pending`.
3. A node polls `GET /api/v1/commands/pending?node_id=...` and receives the oldest pending command.
4. The hub marks it `delivered` when returned.
5. The node applies bounded fields locally and may acknowledge with `POST /api/v1/commands/<id>/ack`.
6. Firmware must enforce safe local limits even if a command is malformed, stale, or manually entered.

The reference host and ESP32 transports acknowledge commands after applying them. `delivered` means transport delivery only, not confirmed application; a missing acknowledgement currently requires operator review or a new command because automatic retry, idempotency keys, and command expiry are future work.

## Failure behavior

- Hub unavailable: MCU nodes continue local control using their last valid configuration.
- Invalid sensor sample: affected control loop output is disabled or recomputed only from valid channels; `safe_off` always outputs zero duty.
- Network interruption: telemetry is lost for that interval in the current HTTP implementation. Store-and-forward buffering is future work.
- Command transport failure: node retains prior state; it must not repeatedly restart or blindly reapply partial command state.
- Power or actuator electronics failure: firmware cannot guarantee safety and `safe_off` is a control state, not a safety-rated function. Physical fusing, appropriate drivers, wiring, enclosure, and an independent emergency stop are required.

## Verification matrix

| Layer | Current verification | Not yet verified |
|---|---|---|
| Portable control core | Compiled with host `g++`; unit test covers convergence and safe-off | Hardware timing, memory use on AVR/ESP32, long-duration stability |
| Host simulator | Deterministic telemetry JSON generation; local HTTP integration | High-fidelity plant physics, fault injection, real-time scheduling |
| Edge hub API | Python unit tests and local integration through host simulator | Docker ARM build, long-duration SQLite operation, backup/restore, migration path |
| ESP32 adaptation | PlatformIO cross-compilation succeeds for `esp32doit-devkit-v1` | CI enforcement, flashing, electrical behavior, Wi-Fi reliability, sensor calibration |
| Arduino Uno adaptation | PlatformIO cross-compilation succeeds for `uno` at 66.6% reported RAM use | Runtime memory headroom, sensor frontend calibration, serial/radio bridging, electrical behavior |
| Electronics | Documentation reference only | Bench validation, thermal/load testing, enclosure safety, field deployment |

## Security and deployment path

The current hub binds to a LAN interface and requires a shared bearer token. That is acceptable only for controlled bench networks. Before a pilot:

1. Require a reverse proxy with TLS and authentication, or a VPN-only deployment.
2. Replace the shared bearer token with per-node credentials and operator identity.
3. Persist command audit metadata (issuer, reason, expiry).
4. Add schema versioning tests and migration discipline.
5. Add offline buffering and idempotency keys to firmware transport.
6. Validate watchdog behavior and physical emergency-stop independence.

## Future data vision boundary

Long-term AGIS vision includes using consenting, governed, regionally contextual pilot data to improve sustainability automation and eventually inform localized agricultural supply/demand intelligence. That vision does not exist as a validated market or AI product today. Any future crop-profitability ranking or commodity-market orchestration must be built only after reliable data acquisition, participant consent, governance, regional pilots, and independent validation.
