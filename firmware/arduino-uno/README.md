# Arduino Uno firmware adaptation

This is a small, networkless reference adaptation of `agis-core` for Arduino Uno-class boards. It demonstrates that the control core can run as a simple sensor/actuator node without Wi-Fi, an operating system, or the edge hub.

## Role and limits

The Uno profile is a bench-harness node, not a finished greenhouse product:

- Temperature and humidity are read as analog voltages on A0/A1 and mapped with placeholder 0–5 V calibration constants. Replace those constants only after selecting and calibrating a real analog sensor frontend.
- Water flow uses a pulse input on pin 2 with the same 450 pulses/litre placeholder as the ESP32 profile; calibration is required.
- Pump/fan PWM outputs on pins 9/10 must feed suitable driver electronics, never loads directly.
- There is no network transport in this profile. A future serial, RS-485, radio, or companion-bridge transport can implement `ICommandTransport` without changing the control core.

## Verification status

`python3 -m platformio run` cross-compiles this profile for Arduino Uno. Memory headroom, physical sensor behavior, actuator behavior, and long-duration stability are not hardware-verified in this iteration.
