"""Black-box smoke test for a built UnifiedBSHost directory.

Starts each packaged Worker, launches its simulator, verifies structured audit
nodes and a binary frame, sends a remote key, and shuts everything down.  This
also exercises the windowed PyInstaller fd-based Worker protocol.
"""

from __future__ import annotations

import argparse
import json
import os
import queue
import subprocess
import sys
import threading
import time
from pathlib import Path

from ..protocol import (
    HEADER,
    decode_binary_frame,
    decode_json,
    encode_json,
)
from ..products import product_list


class PackagedWorker:
    def __init__(self, bundle: Path, product: str, data_dir: Path):
        self.messages: queue.Queue = queue.Queue()
        self.frames: queue.Queue = queue.Queue()
        self.stderr: list[str] = []
        env = os.environ.copy()
        # A packaged Worker must not accidentally import host modules from a
        # developer's source tree; only the copied vendor bundle is valid.
        env.pop("PYTHONPATH", None)
        env["UNIFIED_BS_HOST_DATA"] = str(data_dir)
        self.proc = subprocess.Popen(
            [str(bundle / "UnifiedBSHost.exe"), "--worker", "--product", product],
            cwd=str(bundle), env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, bufsize=0,
        )
        self._reader = threading.Thread(target=self._read_stdout, daemon=True)
        self._stderr_reader = threading.Thread(target=self._read_stderr, daemon=True)
        self._reader.start()
        self._stderr_reader.start()

    def _read_exact(self, count: int) -> bytes:
        data = bytearray()
        while len(data) < count:
            chunk = self.proc.stdout.read(count - len(data))
            if not chunk:
                break
            data.extend(chunk)
        return bytes(data)

    def _read_stdout(self):
        try:
            while True:
                header = self._read_exact(HEADER.size)
                if len(header) != HEADER.size:
                    break
                _magic, kind, size = HEADER.unpack(header)
                payload = self._read_exact(size)
                if len(payload) != size:
                    break
                if kind == 1:
                    self.messages.put(decode_json(payload))
                elif kind == 2:
                    self.frames.put(decode_binary_frame(payload))
        finally:
            self.messages.put(None)

    def _read_stderr(self):
        for raw in iter(self.proc.stderr.readline, b""):
            self.stderr.append(raw.decode("utf-8", "replace").rstrip())

    def send(self, request_id: int, command: str, params=None):
        self.proc.stdin.write(encode_json({
            "type": "command", "id": request_id, "command": command,
            "params": params or {},
        }))
        self.proc.stdin.flush()

    def wait_response(self, request_id: int, timeout: float = 90.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                message = self.messages.get(timeout=max(0.01, deadline - time.monotonic()))
            except queue.Empty:
                break
            if message is None:
                raise AssertionError("worker exited: " + "\n".join(self.stderr[-10:]))
            if message.get("type") == "response" and int(message.get("id", -1)) == request_id:
                return message
        raise AssertionError("timed out waiting for response %s; stderr=%s" %
                             (request_id, "\n".join(self.stderr[-10:])))

    def wait_ready(self, timeout: float = 30.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            message = self.messages.get(timeout=max(0.01, deadline - time.monotonic()))
            if message is None:
                raise AssertionError("worker exited: " + "\n".join(self.stderr[-10:]))
            if message.get("type") == "event" and message.get("event") == "ready":
                return message
        raise AssertionError("timed out waiting for worker ready")

    def wait_frame(self, timeout: float = 15.0):
        return self.frames.get(timeout=timeout)

    def close(self):
        if self.proc.poll() is None:
            try:
                self.send(999999, "shutdown")
                self.proc.wait(timeout=10)
            except Exception:
                self.proc.kill()
                self.proc.wait(timeout=10)
        self.proc.stdin.close()
        self.proc.stdout.close()
        self.proc.stderr.close()


def smoke_product(bundle: Path, product: str, data_dir: Path) -> dict:
    worker = PackagedWorker(bundle, product, data_dir)
    try:
        ready = worker.wait_ready()
        if ready.get("product") != product:
            raise AssertionError("wrong worker product: %r" % ready)
        worker.send(1, "start", {"headless": True})
        started = worker.wait_response(1)
        if not started.get("ok"):
            raise AssertionError("start failed: %s" % started.get("error"))
        result = started["result"]
        nodes = (result.get("audit") or {}).get("nodes")
        if not isinstance(nodes, list) or not nodes or not isinstance(nodes[0], dict):
            raise AssertionError("inspection did not contain structured audit nodes")
        if not any(isinstance(node.get("rect"), list) and len(node["rect"]) == 4
                   for node in nodes):
            raise AssertionError("inspection did not contain clipped node rectangles")
        worker.send(2, "frame")
        framed = worker.wait_response(2)
        if not framed.get("ok"):
            raise AssertionError("frame request failed: %s" % framed.get("error"))
        frame = worker.wait_frame()
        if not frame.ppm.startswith(b"P6\n"):
            raise AssertionError("worker returned a non-PPM frame")
        worker.send(3, "execute_action", {"id": "remote_down"})
        remote = worker.wait_response(3)
        if not remote.get("ok"):
            raise AssertionError("remote action failed: %s" % remote.get("error"))
        worker.send(4, "stop")
        stopped = worker.wait_response(4)
        if not stopped.get("ok"):
            raise AssertionError("stop failed: %s" % stopped.get("error"))
        return {"product": product, "status": "PASS", "nodes": len(nodes),
                "frame": [frame.width, frame.height], "port": result.get("port")}
    finally:
        worker.close()


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bundle", type=Path, required=True)
    parser.add_argument("--data-dir", type=Path)
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--product", choices=[item.key for item in product_list()])
    args = parser.parse_args(argv)
    bundle = args.bundle.resolve()
    exe = bundle / "UnifiedBSHost.exe"
    if not exe.is_file():
        parser.error("not a UnifiedBSHost bundle: %s" % bundle)
    data_dir = (args.data_dir or (bundle.parent / "smoke-data")).resolve()
    data_dir.mkdir(parents=True, exist_ok=True)
    products = [item.key for item in product_list()] if args.all else [args.product or "bs7535"]
    reports = []
    for product in products:
        report = smoke_product(bundle, product, data_dir)
        reports.append(report)
        print(json.dumps(report, ensure_ascii=False), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
