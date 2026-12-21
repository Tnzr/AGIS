# AGIS firmware

This directory is the hardware-agnostic firmware track for AGIS. The control logic is split from board-specific I/O so the same control core can be reused by microcontroller sensor/actuator nodes, Linux-hosted simulation, and future single-board-computer roles.

## Layout

- `core/` — portable C++11 control logic, hardware abstraction interfaces, fixed-buffer telemetry schema serialization, and PlatformIO library metadata.
- `host/` — Linux host simulator that exercises the control loop without hardware and can POST telemetry to the edge hub.
- `esp32/` — ESP32/PlatformIO reference adaptation of the same core interfaces.
- `arduino-uno/` — networkless Arduino Uno bench-node adaptation for small wired/peripheral roles.
- `test_core.cpp` — host-side unit test for convergence and safe-off behavior.

The legacy Arduino/PlatformIO prototype remains in `../AGIS/` for reference. New work should target the portable interfaces in `core/` rather than adding more board-specific logic to that prototype.

## Host build and simulation

```sh
make -C firmware test
./firmware/build-host/agis-host-sim --iterations 20
```

A `firmware/CMakeLists.txt` is also included for environments with CMake, but CMake is not required for the verified host path.

To send simulated telemetry to a local edge hub:

```sh
./firmware/build/agis-host-sim --node-id greenhouse-a --edge http://127.0.0.1:8080 --iterations 60
```

The simulator uses deterministic virtual time; it does not wait for real five-minute sampling intervals.

## Hardware portability contract

A board adaptation implements three interfaces from `core/include/agis/hal.hpp`:

1. `ISensorInput` returns one `SensorSample` with explicit validity flags.
2. `IActuatorOutput` accepts normalized pump/fan duty cycles in the range `0.0` to `1.0`.
3. `IClock` supplies monotonic milliseconds.

`ICommandTransport` is optional. Nodes without networking can use `NullCommandTransport`; networked nodes can use HTTP, serial bridging, MQTT, or another transport without changing control logic.

## Verification status

Verified here: host compilation, unit tests, deterministic plant simulation, and edge-hub HTTP integration. Not verified here: electrical wiring, sensor accuracy, actuator control on physical hardware, outdoor/greenhouse operation, or production deployment. Those require a physical prototype and field test plan.
