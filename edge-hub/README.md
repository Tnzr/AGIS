# AGIS Docker/Linux edge hub

The edge hub is the local central computer for one or more greenhouses. It is intentionally small, inspectable, and hardware-agnostic: any Linux machine that can run Docker — a repurposed laptop, Raspberry Pi 4, Raspberry Pi Zero 2 W, Jetson Nano, mini PC, or server — can host it.

It provides:

- HTTP telemetry ingest for firmware nodes using `agis.telemetry.v1`.
- SQLite persistence in a Docker volume.
- Latest-node operations view and simple browser dashboard.
- Command queueing for target setpoints, manual duty cycles, and `safe_off`.
- A local-first boundary: no cloud dependency and no public exposure by default.

## Run with Docker

```sh
export EDGE_HUB_TOKEN="$(openssl rand -hex 24)"
docker compose -f edge-hub/docker-compose.yml up --build -d
```

or from the repository root:

```sh
export EDGE_HUB_TOKEN="$(openssl rand -hex 24)"
docker compose up --build -d
```

Open `http://localhost:8080` on the hub machine, or `http://<hub-lan-ip>:8080` from another device on the trusted local network.

## Run without Docker

```sh
export EDGE_HUB_TOKEN="$(openssl rand -hex 24)"
python3 edge-hub/edge_hub.py
```

Environment variables:

| Variable | Default | Purpose |
|---|---|---|
| `EDGE_HUB_HOST` | `0.0.0.0` | Bind address |
| `EDGE_HUB_PORT` | `8080` | HTTP port |
| `EDGE_HUB_DB` | `./agis-edge.db` locally, `/data/agis-edge.db` in Docker | SQLite database |
| `EDGE_HUB_TOKEN` | required | Shared bearer token required for `/api/*` access |
| `EDGE_HUB_ALLOW_ORIGIN` | unset | Optional single browser origin for cross-origin dashboards; unset means no cross-origin API access |

## API

### Ingest telemetry

```sh
curl -X POST http://127.0.0.1:8080/api/v1/telemetry \
  -H 'Content-Type: application/json' \
  -d '{
    "schema":"agis.telemetry.v1",
    "node_id":"greenhouse-a",
    "role":"sensor_actuator_node",
    "firmware_version":"0.1.0",
    "timestamp_ms":5000,
    "sensors":{"temperature_c":31.2,"humidity_percent":67.0,"flow_lpm":0.9},
    "actuators":{"pump_duty":0.4,"fan_duty":0.6},
    "status":{"mode":"auto","target_flow_lpm":1.5,"target_temperature_c":28,"target_humidity_percent":55,"actuator_output_valid":true}
  }'
```

### Queue a command

```sh
curl -X POST http://127.0.0.1:8080/api/v1/commands \
  -H 'Content-Type: application/json' \
  -d '{"node_id":"greenhouse-a","target_flow_lpm":1.2,"mode":"auto"}'
```

Nodes poll `GET /api/v1/commands/pending?node_id=greenhouse-a`. A pending command is marked `delivered` when returned; nodes can acknowledge it with `POST /api/v1/commands/<id>/ack` once applied.

### Inspect state

- `GET /healthz`
- `GET /api/v1/status`
- `GET /api/v1/telemetry/latest`
- `GET /api/v1/telemetry?node_id=<id>&limit=100`

## Deployment boundary and hardening

This is a LAN service prototype with a shared bearer token, not a production multi-user security boundary. Do not expose it directly to the public internet. For production pilots, put it behind a VPN or reverse proxy with TLS, replace the shared token with per-node/per-operator credentials, and audit command issuance. Actuator control should retain local firmware limits and a hardware-independent physical emergency stop.

## Verification status

Verified in this repository work: Python syntax/unit-level API behavior and host simulator integration. Not verified here: long-duration Linux service operation, Docker on ARM boards, database migration behavior, physical node interoperability, or field greenhouse control.
