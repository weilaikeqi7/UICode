from __future__ import annotations

import json
import os
import queue
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

from unified_host.protocol import HEADER, decode_json, encode_json
from unified_host.schema import control_map, load_schema

TOOLS_ROOT = Path(__file__).resolve().parents[2]


class WorkerProcess:
    def __init__(self, product: str, data_dir: Path):
        env = os.environ.copy()
        current = env.get("PYTHONPATH", "")
        env["PYTHONPATH"] = str(TOOLS_ROOT) + (os.pathsep + current if current else "")
        env["UNIFIED_BS_HOST_DATA"] = str(data_dir)
        self.product = product
        self.messages: queue.Queue = queue.Queue()
        self.events: list[dict] = []
        self.stderr: list[str] = []
        self.proc = subprocess.Popen(
            [sys.executable, "-m", "unified_host", "--worker", "--product", product],
            cwd=str(TOOLS_ROOT), env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, bufsize=0,
        )
        self._reader = threading.Thread(target=self._read_stdout, daemon=True)
        self._stderr_reader = threading.Thread(target=self._read_stderr, daemon=True)
        self._reader.start()
        self._stderr_reader.start()

    def _read_exact(self, count: int) -> bytes:
        chunks = bytearray()
        while len(chunks) < count:
            chunk = self.proc.stdout.read(count - len(chunks))
            if not chunk:
                break
            chunks.extend(chunk)
        return bytes(chunks)

    def _read_stdout(self):
        try:
            while True:
                header = self._read_exact(HEADER.size)
                if len(header) != HEADER.size:
                    break
                _magic, _kind, size = HEADER.unpack(header)
                payload = self._read_exact(size)
                if len(payload) != size:
                    break
                self.messages.put(decode_json(payload))
        finally:
            self.messages.put(None)

    def _read_stderr(self):
        for raw in iter(self.proc.stderr.readline, b""):
            self.stderr.append(raw.decode("utf-8", "replace").rstrip())

    def send(self, request_id: int, command: str, params=None):
        self.proc.stdin.write(encode_json({
            "type": "command", "id": request_id, "command": command, "params": params or {},
        }))
        self.proc.stdin.flush()

    def wait_response(self, request_id: int, timeout: float = 10.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                message = self.messages.get(timeout=max(0.01, deadline - time.monotonic()))
            except queue.Empty:
                break
            if message is None:
                raise AssertionError("worker exited: " + "\n".join(self.stderr[-10:]))
            if message.get("type") == "event":
                self.events.append(message)
            elif message.get("type") == "response" and int(message.get("id", -1)) == request_id:
                return message
        raise AssertionError("timed out waiting for response %s; stderr=%s" %
                             (request_id, "\n".join(self.stderr[-10:])))

    def wait_event(self, event_type: str, timeout: float = 30.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                message = self.messages.get(timeout=max(0.01, deadline - time.monotonic()))
            except queue.Empty:
                break
            if message is None:
                raise AssertionError("worker exited: " + "\n".join(self.stderr[-10:]))
            if message.get("type") == "event":
                if message.get("event") == event_type:
                    return message
                self.events.append(message)
        raise AssertionError("timed out waiting for event %s; stderr=%s" %
                             (event_type, "\n".join(self.stderr[-10:])))

    def close(self):
        if self.proc.poll() is None:
            try:
                self.send(999999, "shutdown")
                self.proc.wait(timeout=5)
            except Exception:
                self.proc.kill()
                self.proc.wait(timeout=5)
        self.proc.stdin.close()
        self.proc.stdout.close()
        self.proc.stderr.close()


class WorkerTests(unittest.TestCase):
    def test_ping_control_state_selftest_and_shutdown(self):
        with tempfile.TemporaryDirectory(prefix="unified-host-test-") as temp:
            worker = WorkerProcess("bs7535", Path(temp))
            try:
                ready = worker.wait_event("ready")
                self.assertEqual(ready["product"], "bs7535")

                worker.send(1, "ping")
                response = worker.wait_response(1)
                self.assertTrue(response["ok"])
                self.assertTrue(response["result"]["pong"])

                schema = load_schema("bs7535")
                check = next(control for control in control_map(schema).values()
                             if control["type"] == "check")
                value = not bool(check.get("default", False))
                worker.send(2, "set_control", {"id": check["id"], "value": value})
                self.assertTrue(worker.wait_response(2)["ok"])
                worker.send(3, "state")
                state = worker.wait_response(3)["result"]
                self.assertEqual(state["values"][check["id"]], value)

                worker.send(4, "selftest")
                self.assertTrue(worker.wait_response(4)["ok"])
                result = worker.wait_event("workflow_result", timeout=30)
                self.assertEqual(result["kind"], "selftest")
                self.assertEqual(result["status"], "PASS")
            finally:
                worker.close()
            self.assertIsNotNone(worker.proc.poll())

    def test_cli_selftest_output_is_utf8_even_when_stdout_is_gbk(self):
        with tempfile.TemporaryDirectory(prefix="unified-host-test-") as temp:
            env = os.environ.copy()
            env["PYTHONPATH"] = str(TOOLS_ROOT) + (os.pathsep + env["PYTHONPATH"]
                                                   if env.get("PYTHONPATH") else "")
            env["UNIFIED_BS_HOST_DATA"] = temp
            env["PYTHONIOENCODING"] = "gbk"
            result = subprocess.run(
                [sys.executable, "-m", "unified_host", "--selftest", "--product", "bs7535"],
                cwd=str(TOOLS_ROOT), env=env, capture_output=True, timeout=30,
            )
            self.assertEqual(result.returncode, 0, result.stderr.decode("utf-8", "replace"))
            report = json.loads(result.stdout.decode("utf-8"))
            self.assertEqual(report["status"], "PASS")

    def test_unknown_control_returns_structured_error(self):
        with tempfile.TemporaryDirectory(prefix="unified-host-test-") as temp:
            worker = WorkerProcess("zk1756", Path(temp))
            try:
                worker.wait_event("ready")
                worker.send(1, "set_control", {"id": "does_not_exist", "value": 1})
                response = worker.wait_response(1)
                self.assertFalse(response["ok"])
                self.assertIn("unknown control", response["error"])
            finally:
                worker.close()


if __name__ == "__main__":
    unittest.main()
