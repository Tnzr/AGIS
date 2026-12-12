# ESP32 firmware adaptation

This PlatformIO project adapts the portable `agis-core` control loop to the ESP32 DOIT DEVKIT V1 profile. It is a reference implementation, not a field-validated product configuration.

## Configure

Build-time values are intentionally empty by default. Provide local credentials through PlatformIO build flags or a private `platformio_override.ini` that is not committed:

```ini
build_flags =
    -std=gnu++17
    -I../core/include
    -DWIFI_SSID=\"your-network\"
    -DWIFI_PASSWORD=\"your-password\"
    -DEDGE_HOST=\"http://192.168.1.10:8080\"
    -DEDGE_TOKEN=\"your-edge-hub-token\"
    -DNODE_ID=\"greenhouse-a-esp32\"
```

`EDGE_HOST` is the Linux edge hub base URL. Leave it empty for autonomous local control without central command/telemetry upload.

## Pin reference

| Function | Default GPIO | Notes |
|---|---:|---|
| DHT11/DHT22 data | 4 | Needs correct pull-up for the sensor board. |
| Water-flow pulse input | 18 | Assumes 450 pulses/litre; calibrate per sensor. |
| Pump PWM | 5 | Must drive an isolated/protected motor driver, not a pump directly. |
| Fan PWM | 14 | Must use a driver suitable for the fan electrical load. |
| Fan supply enable | 27 | New reference default. The legacy prototype used GPIO12, but GPIO12 is an ESP32 boot-strapping pin; avoid it for new wiring unless the complete boot behavior is reviewed. |

## Verification status

Host core logic and simulation are verified locally, and `pio run` cross-compiles this ESP32 adaptation successfully for `esp32doit-devkit-v1`. Physical flashing, electrical behavior, sensor accuracy, network reliability, and greenhouse control remain unverified until tested on hardware.
