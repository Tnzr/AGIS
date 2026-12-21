#!/usr/bin/env python3

import json
import os
import sys
import tempfile
import threading
import unittest
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))

from edge_hub import EdgeHubServer, Store  # noqa: E402


def request(base, method, path, payload=None):
    data = None if payload is None else json.dumps(payload).encode()
    req = urllib.request.Request(
        base + path,
        data=data,
        method=method,
        headers={"Content-Type": "application/json", "Authorization": "Bearer test-token"},
    )
    try:
        with urllib.request.urlopen(req, timeout=3) as response:
            body = response.read()
            return response.status, json.loads(body) if body else None
    except urllib.error.HTTPError as exc:
        body = exc.read()
        return exc.code, json.loads(body) if body else None


class EdgeHubApiTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.store = Store(os.path.join(cls.tmp.name, "test.db"))
        cls.server = EdgeHubServer(("127.0.0.1", 0), cls.store, auth_token="test-token")
        cls.port = cls.server.server_address[1]
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.base = f"http://127.0.0.1:{cls.port}"

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.store.close()
        cls.tmp.cleanup()

    def test_telemetry_command_flow(self):
        telemetry = {
            "schema": "agis.telemetry.v1",
            "node_id": "test-node",
            "role": "sensor_actuator_node",
            "firmware_version": "0.1.0",
            "timestamp_ms": 1,
            "sensors": {"temperature_c": 30.0, "humidity_percent": 60.0, "flow_lpm": 1.0},
            "actuators": {"pump_duty": 0.4, "fan_duty": 0.5},
            "status": {"mode": "auto", "target_flow_lpm": 1.5},
        }
        status, body = request(self.base, "POST", "/api/v1/telemetry", telemetry)
        self.assertEqual(status, 201)
        self.assertTrue(body["accepted"])

        status, body = request(self.base, "GET", "/api/v1/telemetry/latest")
        self.assertEqual(status, 200)
        self.assertEqual(body["nodes"][0]["payload"]["node_id"], "test-node")

        command = {"node_id": "test-node", "target_flow_lpm": 1.2, "mode": "auto"}
        status, body = request(self.base, "POST", "/api/v1/commands", command)
        self.assertEqual(status, 201)
        command_id = body["id"]

        status, body = request(self.base, "GET", "/api/v1/commands/pending?node_id=test-node")
        self.assertEqual(status, 200)
        self.assertEqual(body["command_id"], command_id)
        self.assertEqual(body["target_flow_lpm"], 1.2)

        status, body = request(self.base, "POST", f"/api/v1/commands/{command_id}/ack", {})
        self.assertEqual(status, 200)
        self.assertTrue(body["acked"])

    def test_api_requires_bearer_token(self):
        req = urllib.request.Request(self.base + "/api/v1/status")
        try:
            urllib.request.urlopen(req, timeout=3)
            self.fail("unauthenticated request unexpectedly succeeded")
        except urllib.error.HTTPError as exc:
            self.assertEqual(exc.code, 401)

    def test_validation_rejects_bad_payload(self):
        status, body = request(self.base, "POST", "/api/v1/telemetry", {"schema": "wrong"})
        self.assertEqual(status, 400)
        self.assertIn("error", body)


if __name__ == "__main__":
    unittest.main()
