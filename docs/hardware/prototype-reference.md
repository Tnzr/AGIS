# AGIS electronics prototype reference

Status: reference architecture and wiring guide for bench prototyping. It is not a validated production electronics design, installation manual, or safety certification. Build and host simulation were verified in software only; physical electronics still require bench testing.

## Prototype product-line concept

AGIS should support a graduated product line rather than one fixed board:

1. **Bench development kit** — one MCU node, one pump/fan driver channel, basic environmental sensing, local edge hub on a laptop.
2. **Pilot greenhouse node** — enclosed MCU sensor/actuator node with wired or wireless telemetry to a local hub.
3. **Redundancy-oriented greenhouse deployment** — one or more MCU nodes plus a dedicated Linux edge hub; redundant storage or a second hub is a future option, not a validated failover design.
4. **Vision-assisted research node** — Jetson/Pi-class compute publishing plant-health observations for validation before any automation use.

These are prototype tiers, not commercially available products.

## Hardware roles

| Hardware | Best role | Strengths | Constraints / honest status |
|---|---|---|---|
| ESP32 DevKit | Networked sensor/actuator MCU node | Wi-Fi, PWM, interrupts, enough memory for control core and JSON/HTTP reference transport | Requires careful power design and driver electronics; current adaptation is not flash-tested here |
| Arduino Uno-class board | Small wired sensor node or actuator peripheral | Simple, inexpensive, widely available, easy education/bench use; cross-compiled reference firmware exists | Limited RAM/flash/networking; not suitable as the edge hub or full JSON/HTTP node without a bridge; current profile uses bench analog inputs and has no network transport |
| Raspberry Pi Zero / Zero 2 W | Small Linux edge hub for one small greenhouse | Low cost, Linux/Docker-capable in principle, easy local service deployment | Original Zero is very constrained; ARM Docker image and real performance still unverified |
| Raspberry Pi 4 | Preferred small edge hub | More memory/CPU, USB/storage options, good Linux support | Needs reliable power, cooling, storage wear planning, enclosure |
| Jetson Nano | Optional edge AI/vision worker | GPU acceleration for future computer vision | Not required for basic control; higher power/cost; vision features not implemented or validated |
| Repurposed laptop/mini PC | Dedicated or temporary greenhouse central hub | Cheap/available, x86 Docker support; a laptop battery may provide brief ride-through | Battery ride-through is not a validated UPS or safe-shutdown design; may be physically unsuitable for humid greenhouse environments without enclosure/placement planning |

## Reference signal chain

```text
Sensors                         MCU node                       Power/actuator electronics
DHT11/DHT22  ───────────────┐
Water-flow pulse ───────────┼──> ESP32/Arduino ── PWM/GPIO ──> MOSFET/relay driver ──> pump/fan
Future soil/light/level ────┘        │                                  │
                                     │                                  ├─ flyback/protection
                                     └─ HTTP/other transport ──> Linux edge hub
```

A GPIO must never drive a pump or fan directly. Use a driver rated for the load, appropriate flyback protection for inductive loads, correct wire gauge, fusing, and a physical emergency stop.

## ESP32 reference pin map

This map preserves the legacy prototype defaults in `firmware/esp32`. Confirm pin capability and board labeling before wiring because ESP32 dev-board variants differ.

| Signal | GPIO | Direction | Prototype note |
|---|---:|---|---|
| DHT data | 4 | input | DHT11 is low accuracy and acceptable only for early bench work; consider SHT31/SHT35 or another calibrated sensor later |
| Water-flow pulse | 18 | interrupt input | Firmware assumes 450 pulses/litre; every flow sensor must be calibrated |
| Pump PWM | 5 | output | Connect only to a suitable pump driver input |
| Fan PWM | 14 | output | Connect only to a suitable fan driver input |
| Fan supply enable | 27 | output | New reference default; avoid legacy GPIO12 for new wiring because it is an ESP32 boot-strapping pin and external pull states can prevent booting |
| I2C SDA/SCL for future sensors | 21/22 typical | bus | Not yet implemented in the portable firmware adaptation |

## Power and protection checklist

Before connecting pumps, fans, or mains-powered equipment:

- Separate logic power from actuator power where appropriate; connect grounds only according to the driver design.
- Size MOSFETs/relays for stall current and thermal load, not only nominal current.
- Use flyback diodes or driver boards with integrated inductive-load protection.
- Add input/output fusing appropriate to the supply and wire gauge.
- Keep water, nutrient solution, condensation, and electronics physically separated.
- Use an enclosure with strain relief and ventilation/thermal planning.
- Add a manual emergency stop that removes actuator power independently of software.
- Treat mains voltage as out of scope for bench prototypes unless a qualified person designs and reviews it.

## Bench validation sequence

Do not skip directly to greenhouse installation:

1. **No-load firmware test** — host simulation passes; MCU boots with outputs disabled.
2. **Bench output test** — verify PWM/enable signals with a multimeter or oscilloscope before connecting loads.
3. **Low-risk actuator test** — test a small fan first, then a pump with water in a controlled container.
4. **Sensor calibration** — compare temperature/humidity/flow readings against references and record calibration constants.
5. **Network failure test** — disconnect the hub and confirm the intended fallback control behavior.
6. **Power failure/recovery test** — confirm outputs boot safe and do not unexpectedly energize.
7. **Soak test** — run continuously in bench conditions before any plant-dependent use.
8. **Pilot review** — inspect wiring, enclosure, drainage, and emergency-stop behavior before live greenhouse use.

## Prototype documentation gaps

The following are not yet complete and must not be implied:

- Production PCB schematic/layout review.
- Bill of materials with validated alternates and regional sourcing.
- enclosure CAD, ingress protection, thermal validation, or cable management design.
- Electrical safety certification or regulatory review.
- agronomic control validation, crop-specific recipes, or AI/vision validation.
