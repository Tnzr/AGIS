#!/usr/bin/env python3
"""AGIS local greenhouse edge hub.

Stdlib-only HTTP service for telemetry ingest, SQLite persistence, pending command
dispatch, and a small operations dashboard. It is designed for local LAN use on
Linux hosts, Raspberry Pi, Jetson, or repurposed laptops.
"""

from __future__ import annotations

import json
import os
import sqlite3
import threading
import time
from datetime import datetime, timezone
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import parse_qs, urlparse

TELEMETRY_SCHEMA = "agis.telemetry.v1"
COMMAND_SCHEMA = "agis.command.v1"
VALID_MODES = {"auto", "manual", "safe_off"}
COMMAND_FIELDS = {
    "target_flow_lpm",
    "target_temperature_c",
    "target_humidity_percent",
    "mode",
    "manual",
}
ROOT = Path(__file__).resolve().parent


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z")


def json_bytes(payload: Any) -> bytes:
    return json.dumps(payload, separators=(",", ":")).encode("utf-8")


class Store:
    def __init__(self, path: str):
        parent = os.path.dirname(os.path.abspath(path))
        if parent:
            os.makedirs(parent, exist_ok=True)
        self.conn = sqlite3.connect(path, check_same_thread=False)
        self.conn.row_factory = sqlite3.Row
        self.lock = threading.Lock()
        with self.lock:
            self.conn.executescript(
                """
                PRAGMA journal_mode=WAL;
                CREATE TABLE IF NOT EXISTS telemetry (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    node_id TEXT NOT NULL,
                    received_at TEXT NOT NULL,
                    payload TEXT NOT NULL
                );
                CREATE INDEX IF NOT EXISTS telemetry_node_time
                    ON telemetry(node_id, id DESC);
                CREATE TABLE IF NOT EXISTS commands (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    node_id TEXT NOT NULL,
                    created_at TEXT NOT NULL,
                    delivered_at TEXT,
                    acked_at TEXT,
                    status TEXT NOT NULL,
                    payload TEXT NOT NULL
                );
                CREATE INDEX IF NOT EXISTS commands_node_status
                    ON commands(node_id, status, id);
                """
            )
            self.conn.commit()

    def close(self) -> None:
        with self.lock:
            self.conn.close()

    def add_telemetry(self, payload: dict[str, Any]) -> dict[str, Any]:
        received_at = utc_now()
        with self.lock:
            cur = self.conn.execute(
                "INSERT INTO telemetry(node_id, received_at, payload) VALUES (?, ?, ?)",
                (payload["node_id"], received_at, json.dumps(payload, separators=(",", ":"))),
            )
            self.conn.commit()
            row_id = cur.lastrowid
        return {"id": row_id, "node_id": payload["node_id"], "received_at": received_at}

    def telemetry_rows(self, node_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        limit = max(1, min(limit, 1000))
        sql = "SELECT id, node_id, received_at, payload FROM telemetry"
        args: list[Any] = []
        if node_id:
            sql += " WHERE node_id = ?"
            args.append(node_id)
        sql += " ORDER BY id DESC LIMIT ?"
        args.append(limit)
        with self.lock:
            rows = self.conn.execute(sql, args).fetchall()
        return [self._telemetry_out(row) for row in rows]

    def latest_telemetry(self) -> list[dict[str, Any]]:
        with self.lock:
            rows = self.conn.execute(
                """
                SELECT t.id, t.node_id, t.received_at, t.payload
                FROM telemetry t
                JOIN (SELECT node_id, MAX(id) AS max_id FROM telemetry GROUP BY node_id) latest
                  ON latest.max_id = t.id
                ORDER BY t.node_id
                """
            ).fetchall()
        return [self._telemetry_out(row) for row in rows]

    @staticmethod
    def _telemetry_out(row: sqlite3.Row) -> dict[str, Any]:
        return {
            "id": row["id"],
            "node_id": row["node_id"],
            "received_at": row["received_at"],
            "payload": json.loads(row["payload"]),
        }

    def create_command(self, node_id: str, command: dict[str, Any]) -> dict[str, Any]:
        payload = {"schema": COMMAND_SCHEMA, "node_id": node_id, **command}
        created_at = utc_now()
        with self.lock:
            cur = self.conn.execute(
                "INSERT INTO commands(node_id, created_at, status, payload) VALUES (?, ?, 'pending', ?)",
                (node_id, created_at, json.dumps(payload, separators=(",", ":"))),
            )
            self.conn.commit()
            command_id = cur.lastrowid
        return {"id": command_id, "node_id": node_id, "status": "pending", "created_at": created_at, "command": payload}

    def pop_pending_command(self, node_id: str) -> dict[str, Any] | None:
        with self.lock:
            row = self.conn.execute(
                "SELECT id, payload FROM commands WHERE node_id = ? AND status = 'pending' ORDER BY id LIMIT 1",
                (node_id,),
            ).fetchone()
            if row is None:
                return None
            delivered_at = utc_now()
            self.conn.execute(
                "UPDATE commands SET status = 'delivered', delivered_at = ? WHERE id = ?",
                (delivered_at, row["id"]),
            )
            self.conn.commit()
        payload = json.loads(row["payload"])
        payload["command_id"] = row["id"]
        payload["delivered_at"] = delivered_at
        return payload

    def ack_command(self, command_id: int) -> bool:
        with self.lock:
            cur = self.conn.execute(
                "UPDATE commands SET status = 'acked', acked_at = ? WHERE id = ? AND status = 'delivered'",
                (utc_now(), command_id),
            )
            self.conn.commit()
            return cur.rowcount == 1

    def status(self) -> dict[str, Any]:
        with self.lock:
            nodes = self.conn.execute("SELECT COUNT(DISTINCT node_id) FROM telemetry").fetchone()[0]
            telemetry_count = self.conn.execute("SELECT COUNT(*) FROM telemetry").fetchone()[0]
            command_counts = {
                row["status"]: row["count"]
                for row in self.conn.execute("SELECT status, COUNT(*) AS count FROM commands GROUP BY status")
            }
        return {
            "service": "agis-edge-hub",
            "schema": TELEMETRY_SCHEMA,
            "time": utc_now(),
            "nodes_seen": nodes,
            "telemetry_messages": telemetry_count,
            "commands": command_counts,
        }


class EdgeHubHandler(BaseHTTPRequestHandler):
    server_version = "AGISEdgeHub/0.1"

    def authorized(self) -> bool:
        token = self.server.auth_token  # type: ignore[attr-defined]
        if not token:
            return True
        return self.headers.get("Authorization") == f"Bearer {token}"

    @property
    def store(self) -> Store:
        return self.server.store  # type: ignore[attr-defined]

    def log_message(self, fmt: str, *args: Any) -> None:
        print(f"{self.address_string()} - {fmt % args}", flush=True)

    def _send(self, status: int, body: bytes = b"", content_type: str = "application/json") -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        allow_origin = self.server.allow_origin  # type: ignore[attr-defined]
        if allow_origin:
            self.send_header("Access-Control-Allow-Origin", allow_origin)
            self.send_header("Access-Control-Allow-Headers", "Content-Type, Authorization")
            self.send_header("Access-Control-Allow-Methods", "GET,POST,OPTIONS")
        self.end_headers()
        if body:
            self.wfile.write(body)

    def _json(self, payload: Any, status: int = 200) -> None:
        self._send(status, json_bytes(payload))

    def _error(self, status: int, message: str) -> None:
        self._json({"error": message}, status)

    def _read_json(self) -> dict[str, Any] | None:
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            self._error(HTTPStatus.BAD_REQUEST, "invalid Content-Length")
            return None
        if length <= 0 or length > 1024 * 1024:
            self._error(HTTPStatus.BAD_REQUEST, "missing or oversized JSON body")
            return None
        try:
            data = json.loads(self.rfile.read(length))
        except json.JSONDecodeError:
            self._error(HTTPStatus.BAD_REQUEST, "invalid JSON")
            return None
        if not isinstance(data, dict):
            self._error(HTTPStatus.BAD_REQUEST, "JSON body must be an object")
            return None
        return data

    def do_OPTIONS(self) -> None:  # noqa: N802 - stdlib handler API
        self._send(HTTPStatus.NO_CONTENT)

    def do_GET(self) -> None:  # noqa: N802 - stdlib handler API
        parsed = urlparse(self.path)
        query = parse_qs(parsed.query)
        path = parsed.path.rstrip("/") or "/"

        if path.startswith("/api/") and not self.authorized():
            self._error(HTTPStatus.UNAUTHORIZED, "missing or invalid bearer token")
        elif path == "/healthz":
            self._json({"ok": True, "time": utc_now()})
        elif path == "/api/v1/status":
            self._json(self.store.status())
        elif path == "/api/v1/telemetry/latest":
            self._json({"nodes": self.store.latest_telemetry()})
        elif path == "/api/v1/telemetry":
            node_id = query.get("node_id", [None])[0]
            try:
                limit = int(query.get("limit", ["100"])[0])
            except ValueError:
                self._error(HTTPStatus.BAD_REQUEST, "limit must be an integer")
                return
            self._json({"telemetry": self.store.telemetry_rows(node_id, limit)})
        elif path == "/api/v1/commands/pending":
            node_id = query.get("node_id", [""])[0]
            if not node_id:
                self._error(HTTPStatus.BAD_REQUEST, "node_id is required")
                return
            command = self.store.pop_pending_command(node_id)
            if command is None:
                self._send(HTTPStatus.NO_CONTENT)
            else:
                self._json(command)
        elif path == "/":
            index = ROOT / "static" / "index.html"
            self._send(HTTPStatus.OK, index.read_bytes(), "text/html; charset=utf-8")
        else:
            self._error(HTTPStatus.NOT_FOUND, "not found")

    def do_POST(self) -> None:  # noqa: N802 - stdlib handler API
        parsed = urlparse(self.path)
        path = parsed.path.rstrip("/")
        if path.startswith("/api/") and not self.authorized():
            self._error(HTTPStatus.UNAUTHORIZED, "missing or invalid bearer token")
            return
        data = self._read_json()
        if data is None:
            return

        if path == "/api/v1/telemetry":
            error = validate_telemetry(data)
            if error:
                self._error(HTTPStatus.BAD_REQUEST, error)
                return
            result = self.store.add_telemetry(data)
            self._json({"accepted": True, **result}, HTTPStatus.CREATED)
        elif path == "/api/v1/commands":
            command, error = validate_command_request(data)
            if error:
                self._error(HTTPStatus.BAD_REQUEST, error)
                return
            self._json(self.store.create_command(data["node_id"], command), HTTPStatus.CREATED)
        elif path.startswith("/api/v1/commands/") and path.endswith("/ack"):
            parts = path.split("/")
            try:
                command_id = int(parts[-2])
            except (ValueError, IndexError):
                self._error(HTTPStatus.BAD_REQUEST, "invalid command id")
                return
            if self.store.ack_command(command_id):
                self._json({"acked": True, "id": command_id})
            else:
                self._error(HTTPStatus.NOT_FOUND, "delivered command not found")
        else:
            self._error(HTTPStatus.NOT_FOUND, "not found")


def validate_telemetry(data: dict[str, Any]) -> str | None:
    if data.get("schema") != TELEMETRY_SCHEMA:
        return "schema must be agis.telemetry.v1"
    if not isinstance(data.get("node_id"), str) or not data["node_id"].strip():
        return "node_id must be a non-empty string"
    if not isinstance(data.get("timestamp_ms"), (int, float)):
        return "timestamp_ms must be numeric"
    if not isinstance(data.get("sensors"), dict):
        return "sensors must be an object"
    if not isinstance(data.get("status"), dict):
        return "status must be an object"
    mode = data["status"].get("mode")
    if mode is not None and mode not in VALID_MODES:
        return "status.mode must be auto, manual, or safe_off"
    return None


def validate_command_request(data: dict[str, Any]) -> tuple[dict[str, Any], str | None]:
    node_id = data.get("node_id")
    if not isinstance(node_id, str) or not node_id.strip():
        return {}, "node_id must be a non-empty string"
    command = {key: value for key, value in data.items() if key in COMMAND_FIELDS}
    if not command:
        return {}, "at least one command field is required"
    if "mode" in command and command["mode"] not in VALID_MODES:
        return {}, "mode must be auto, manual, or safe_off"
    for key in ("target_flow_lpm", "target_temperature_c", "target_humidity_percent"):
        if key in command and not isinstance(command[key], (int, float)):
            return {}, f"{key} must be numeric"
    if "target_flow_lpm" in command and command["target_flow_lpm"] < 0:
        return {}, "target_flow_lpm must be non-negative"
    if "target_temperature_c" in command and not -40 <= command["target_temperature_c"] <= 80:
        return {}, "target_temperature_c must be between -40 and 80"
    if "target_humidity_percent" in command and not 0 <= command["target_humidity_percent"] <= 100:
        return {}, "target_humidity_percent must be between 0 and 100"
    if "manual" in command:
        manual = command["manual"]
        if not isinstance(manual, dict):
            return {}, "manual must be an object"
        for key in ("pump_duty", "fan_duty"):
            if key in manual:
                if not isinstance(manual[key], (int, float)) or not 0 <= manual[key] <= 1:
                    return {}, f"manual.{key} must be numeric from 0 to 1"
    return command, None


class EdgeHubServer(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, address: tuple[str, int], store: Store, auth_token: str | None = None, allow_origin: str | None = None):
        self.store = store
        self.auth_token = auth_token
        self.allow_origin = allow_origin
        super().__init__(address, EdgeHubHandler)


def run(host: str, port: int, db_path: str, auth_token: str, allow_origin: str | None = None) -> None:
    store = Store(db_path)
    server = EdgeHubServer((host, port), store, auth_token, allow_origin)
    print(f"AGIS edge hub listening on http://{host}:{port} (db: {db_path})", flush=True)
    try:
        server.serve_forever()
    finally:
        store.close()


def main() -> None:
    if not os.environ.get("EDGE_HUB_TOKEN"):
        raise SystemExit("EDGE_HUB_TOKEN is required; set a long random bearer token before starting the hub")
    run(
        os.environ.get("EDGE_HUB_HOST", "0.0.0.0"),
        int(os.environ.get("EDGE_HUB_PORT", "8080")),
        os.environ.get("EDGE_HUB_DB", "./agis-edge.db"),
        os.environ.get("EDGE_HUB_TOKEN", ""),
        os.environ.get("EDGE_HUB_ALLOW_ORIGIN") or None,
    )


if __name__ == "__main__":
    main()
