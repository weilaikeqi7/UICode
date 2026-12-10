"""Comprehensive tests for UnifiedBSHost v2 4-layer plugin architecture."""

from __future__ import annotations

import json
import os
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

TESTS_DIR = Path(__file__).resolve().parent
HOST_ROOT = TESTS_DIR.parent
TOOLS_ROOT = HOST_ROOT.parent
UICODE_ROOT = TOOLS_ROOT.parent
if str(TOOLS_ROOT) not in sys.path:
    sys.path.insert(0, str(TOOLS_ROOT))

from unified_host.core import registry_data
from unified_host.core import wire_codec as link
from unified_host.core.fault_injector import FaultInjector
from unified_host.core.transport import BoardAgentTransport, TraceRecorder, TraceReplaySession
from unified_host.core.twin import DeviceTwin
from unified_host.product_adapter import run_generic_offline_selftest
from unified_host.products import (
    discover_products,
    get_product,
    load_manifest_file,
    reload_products,
    render_product_toml,
)
from unified_host.schema import build_schema, validate_schema


class _MemorySim:
    """Minimal in-memory mock simulator recording pushed structs and raw frames."""

    def __init__(self, accept: bool = True):
        self.accept = accept
        self.pushed: list[tuple[str, Any, int | None]] = []

    def push_struct(self, name: str, values=None, msg_type=None, strict=True, clamp_bounds=False):
        self.pushed.append(("struct:" + name, dict(values or {}), msg_type))
        return self.accept, "" if self.accept else "rejected"

    def push_ipc(self, msg_type: int, payload=b"", strings=(), timeout=1.0):
        self.pushed.append(("ipc", (payload, tuple(strings)), msg_type))
        if msg_type == 0x00010203:
            return False, "unknown msg"
        return self.accept, "" if self.accept else "rejected"

    def push_raw_frame(self, msg_type: int, mtext: bytes, timeout=1.0):
        self.pushed.append(("raw", mtext, msg_type))
        # Simulate validator rejecting malformed/truncated/unknown frames in offline mock
        return False, "mock validator rejected"


class TestV2Architecture(unittest.TestCase):
    def test_protocol_headers_sync_and_counts(self):
        script = UICODE_ROOT / "tools" / "gen_wire_tables.py"
        res = subprocess.run(
            [sys.executable, str(script), "--check"],
            cwd=str(UICODE_ROOT),
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res.returncode, 0, msg=res.stdout + "\n" + res.stderr)
        self.assertEqual(len(registry_data.NOTIFY_STRUCT_TO_MSG), 40)
        self.assertEqual(len(registry_data.REQ_TO_RESPONSE_STRUCT), 95)
        self.assertGreaterEqual(len(registry_data.STRUCTS), 190)

    def test_wifi_password_redacted_in_logs_and_trace(self):
        sim = _MemorySim()
        twin = DeviceTwin("rg26c", sim=sim, stdout_log=False)
        secret = "SuperSecret!99"
        twin.wifi_ssid = "RG_TEST_AP"
        twin.wifi_password = secret
        twin.wifi_url = "rtsp://192.168.1.1/stream"

        with tempfile.TemporaryDirectory() as tmpdir:
            trace_path = Path(tmpdir) / "wifi.jsonl"
            twin.trace_recorder.start(trace_path)

            msg_id = link.find_msg("MSG_4_REQ_RES_GET_WIFI_INFO", exact=True)
            req_frame = link.ipc_frame(msg_id, b"")
            twin.handle_tx_frame(msg_id, req_frame)

            twin.trace_recorder.stop()
            trace_text = trace_path.read_text(encoding="utf-8")

        self.assertNotIn(secret, trace_text)
        self.assertIn("[REDACTED", trace_text)
        for rec in twin.records:
            serialized = json.dumps(rec, ensure_ascii=False, default=str)
            self.assertNotIn(secret, serialized, msg=f"plaintext password leaked in record: {rec}")

    def test_fault_injector_scenarios_and_async_delay(self):
        sim = _MemorySim()
        twin = DeviceTwin("bs7535", sim=sim, stdout_log=False)
        fi = twin.fault_injector

        matrix = fi.run_fault_matrix()
        # In _MemorySim: all 6 named scenarios pass AND 3 bad_frame checks return accepted=False
        self.assertEqual(matrix["status"], "PASS", msg=str(matrix["failures"]))

        # Explicitly exercise async delay timer delivery
        delivered = threading.Event()
        twin.fault_injector.set_delay_rule("MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA", 40)
        msg_id = link.find_msg("MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA", exact=True)
        before_count = len(sim.pushed)

        orig_send = twin.send_response_struct

        def _wrapped(*args, **kwargs):
            res = orig_send(*args, **kwargs)
            delivered.set()
            return res

        twin.send_response_struct = _wrapped
        try:
            twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, b""))
            # Immediate synchronous push should NOT have occurred yet
            self.assertEqual(len(sim.pushed), before_count)
            self.assertTrue(delivered.wait(timeout=2.0), "delayed response timer did not fire")
            self.assertGreater(len(sim.pushed), before_count)
        finally:
            twin.send_response_struct = orig_send
            twin.fault_injector.clear_delay_rules()

    def test_zero_code_product_fourth_toml_manifest(self):
        self.addCleanup(reload_products)
        with tempfile.TemporaryDirectory() as tmpdir:
            tmp_path = Path(tmpdir)
            for enable_ptz, expected_has_ptz in ((True, True), (False, False)):
                caps = ["power_sd", "system_ui", "compass", "selftest_dialogs"]
                if enable_ptz:
                    caps.append("ptz")
                toml_text = render_product_toml(
                    product_id="ht8800",
                    title="HT8800",
                    simulator_exe="ht8800UiAarch64V01c01Glibc.exe",
                    default_port=29388,
                    resolutions=[{
                        "label": "1920x1080 (Full HD)",
                        "width": 1920,
                        "height": 1080,
                        "fb_width": 1920,
                        "fb_height": 1080,
                        "framed": False,
                    }],
                    key_scheme="four_key",
                    languages=[{"code": "zh", "label": "中文", "rtl": False}],
                    capabilities=caps,
                    geo_profile="generic",
                )
                manifest_dir = tmp_path / "ht8800"
                manifest_dir.mkdir(parents=True, exist_ok=True)
                manifest_path = manifest_dir / "product.toml"
                manifest_path.write_text(toml_text, encoding="utf-8")

                prod = load_manifest_file(manifest_path)
                self.assertEqual(prod.key, "ht8800")
                self.assertEqual(prod.canvas_width, 1920)

                discovered = discover_products(extra_dirs=[tmp_path])
                self.assertIn("ht8800", discovered)

                reload_products(extra_dirs=[tmp_path])
                schema = build_schema("ht8800")
                validate_schema(schema)

                all_group_ids = {
                    g.get("id")
                    for t in schema.get("left_tabs", [])
                    for g in t.get("groups", [])
                }
                has_ptz = "grp_ptz" in all_group_ids
                self.assertEqual(has_ptz, expected_has_ptz)

                selftest = run_generic_offline_selftest("ht8800")
                self.assertEqual(selftest["status"], "PASS", msg=str(selftest))

    def test_board_agent_transport_trace_record_and_replay_loopback(self):
        srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        srv.bind(("127.0.0.1", 0))
        srv.listen(2)
        port = srv.getsockname()[1]

        rx_seen: list[bytes] = []
        stop_evt = threading.Event()
        msg_ver = link.find_msg("MSG_4_REQ_RES_GET_VERSION_INFO", exact=True)
        tx_ipc_body = struct.pack("<II", msg_ver, len(link.ipc_frame(msg_ver, b""))) + link.ipc_frame(msg_ver, b"")

        def _server_loop():
            conn, _addr = srv.accept()
            with conn:
                conn.settimeout(2.0)
                reader = link.Reader()
                while not stop_evt.is_set():
                    try:
                        chunk = conn.recv(4096)
                    except (socket.timeout, OSError):
                        continue
                    if not chunk:
                        break
                    for frame in reader.feed(chunk):
                        if frame.kind == link.KIND_CONTROL and frame.base_op == link.OP_HELLO:
                            payload = json.dumps({
                                "mode": "board_agent",
                                "supports_geo": False,
                                "supports_video": False,
                            }).encode("utf-8")
                            conn.sendall(link.envelope(
                                link.KIND_CONTROL,
                                link.OP_HELLO | link.OP_REPLY_BIT,
                                frame.seq,
                                payload,
                                flags=link.FLAG_REPLY,
                            ))
                        elif frame.kind == link.KIND_RX_IPC:
                            rx_seen.append(frame.payload)
                            conn.sendall(link.envelope(
                                link.KIND_CONTROL,
                                link.OP_RX_IPC | link.OP_REPLY_BIT,
                                frame.seq,
                                b"\x01",
                                flags=link.FLAG_REPLY,
                            ))
                            # Push a sample TX->Host request back to client
                            conn.sendall(link.envelope(link.KIND_TX_IPC, 0, frame.seq + 1, tx_ipc_body))
                        elif frame.kind == link.KIND_CONTROL and frame.base_op == link.OP_QUIT:
                            conn.sendall(link.envelope(
                                link.KIND_CONTROL,
                                link.OP_QUIT | link.OP_REPLY_BIT,
                                frame.seq,
                                b"{}",
                                flags=link.FLAG_REPLY,
                            ))
                            return

        t = threading.Thread(target=_server_loop, daemon=True)
        t.start()

        transport = BoardAgentTransport("127.0.0.1", port=port, timeout=3.0)
        try:
            transport.connect_and_hello()
            self.assertEqual(transport.hello_info.get("mode"), "board_agent")
            self.assertFalse(transport.supports_geo)

            sim = _MemorySim()
            twin = DeviceTwin("rg26c", sim=sim, stdout_log=False)

            with tempfile.TemporaryDirectory() as tmpdir:
                trace_path = Path(tmpdir) / "session.jsonl"
                twin.trace_recorder.start(trace_path)

                ok, reason = transport.push_ipc(
                    link.find_msg("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", exact=True),
                    link.pack_struct("UiNotificationVideoZoomInfo", {"zoomValue": 2.0, "precision": 1}, header=True)[link.IPC_HEADER_BYTES:],
                )
                self.assertTrue(ok, reason)
                self.assertEqual(len(rx_seen), 1)

                # Receive the TX frame pushed by server (may already be buffered during push_ipc wait)
                deadline = time.time() + 2.0
                got_tx = None
                while time.time() < deadline:
                    fr = transport._take_of_kind(link.KIND_TX_IPC)
                    if fr is not None:
                        mtype, mlen = struct.unpack_from("<II", fr.payload, 0)
                        got_tx = (mtype, fr.payload[8:8 + mlen])
                        break
                    try:
                        transport._pump_once(0.2)
                    except (socket.timeout, TimeoutError):
                        continue
                self.assertIsNotNone(got_tx)
                twin.handle_tx_frame(got_tx[0], got_tx[1])

                # Also record a TX->UI notification for replay verification
                twin.send_notify("UiNotificationVideoZoomInfo", {"zoomValue": 3.0, "precision": 1})
                twin.trace_recorder.stop()

                replay = TraceReplaySession(trace_path)
                self.assertGreaterEqual(replay.total, 2)
                results = replay.replay_all(twin=twin)
                self.assertEqual(len(results), replay.total)
                self.assertTrue(any(r["replayed_to_sim"] for r in results))
        finally:
            stop_evt.set()
            transport.stop(graceful=True)
            srv.close()
            t.join(timeout=2.0)

    def test_camera_exposure_info_wire_and_twin(self):
        msg_id = link.find_msg("MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO", exact=True)
        self.assertEqual(msg_id, 0x03040109)

        fields = {
            "result": 0,
            "exposureType": 0,
            "exposureTimeType": 1,
            "ispDigitalGainType": 0,
            "sensorDigitalGainType": 1,
            "sensorAnalogGainType": 0,
            "minExposureTimeUs": 2000,
            "maxExposureTimeUs": 250000,
            "exposureTimeUs": 125000,
            "ispDigitalGain": 40,
            "sensorDigitalGain": 60,
            "sensorAnalogGain": 80,
        }
        raw = link.pack_struct("UiResponseGetCameraExposureInfo", fields, header=True)
        self.assertEqual(len(raw), 39)
        self.assertEqual(raw[18:], struct.pack("<BBBBBBIIIBBB", 0, 0, 1, 0, 1, 0, 2000, 250000, 125000, 40, 60, 80))

        unpacked, end_pos = link.unpack_struct("UiResponseGetCameraExposureInfo", raw, has_header=True)
        self.assertEqual(end_pos, 39)
        self.assertEqual(unpacked, fields)

        sim = _MemorySim()
        twin = DeviceTwin("bs7535", sim=sim, stdout_log=False)

        adj_msg = link.find_msg("MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST", exact=True)
        manual_req = link.pack_struct("UiRequestAdjustCameraExposure", {
            "exposureType": 0,
            "exposureTimeUs": 7000,
            "manualIspDigitalGain": 40,
            "manualSensorDigitalGain": 60,
            "manualSensorAnalogGain": 80,
        }, header=False)
        twin.handle_tx_frame(adj_msg, link.ipc_frame(adj_msg, manual_req))

        twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, b""))
        kind, pushed_fields, pushed_msg = sim.pushed[-1]
        self.assertEqual(kind, "struct:UiResponseGetCameraExposureInfo")
        self.assertEqual(pushed_msg, msg_id)
        self.assertEqual(pushed_fields, {
            "result": 0,
            "exposureType": 0,
            "exposureTimeType": 0,
            "ispDigitalGainType": 0,
            "sensorDigitalGainType": 0,
            "sensorAnalogGainType": 0,
            "minExposureTimeUs": 100,
            "maxExposureTimeUs": 33000,
            "exposureTimeUs": 7000,
            "ispDigitalGain": 40,
            "sensorDigitalGain": 60,
            "sensorAnalogGain": 80,
        })

        # Manual overall with mixed per-item auto sentinels
        mixed_req = link.pack_struct("UiRequestAdjustCameraExposure", {
            "exposureType": 0,
            "exposureTimeUs": 0xFFFFFFFF,
            "manualIspDigitalGain": 30,
            "manualSensorDigitalGain": 0xFF,
            "manualSensorAnalogGain": 50,
        }, header=False)
        twin.handle_tx_frame(adj_msg, link.ipc_frame(adj_msg, mixed_req))
        twin.state["exp_info_min_us"] = 0
        twin.state["exp_info_max_us"] = 0
        twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, b""))
        kind, pushed_fields, pushed_msg = sim.pushed[-1]
        self.assertEqual(kind, "struct:UiResponseGetCameraExposureInfo")
        self.assertEqual(pushed_fields, {
            "result": 0,
            "exposureType": 0,
            "exposureTimeType": 1,
            "ispDigitalGainType": 0,
            "sensorDigitalGainType": 1,
            "sensorAnalogGainType": 0,
            "minExposureTimeUs": 0,
            "maxExposureTimeUs": 0,
            "exposureTimeUs": 7000,
            "ispDigitalGain": 30,
            "sensorDigitalGain": 60,
            "sensorAnalogGain": 50,
        })

        auto_req = link.pack_struct("UiRequestAdjustCameraExposure", {
            "exposureType": 1,
            "exposureTimeUs": 0xFFFFFFFF,
            "manualIspDigitalGain": 0xFF,
            "manualSensorDigitalGain": 0xFF,
            "manualSensorAnalogGain": 0xFF,
        }, header=False)
        twin.handle_tx_frame(adj_msg, link.ipc_frame(adj_msg, auto_req))
        twin.state["exp_info_min_us"] = None
        twin.state["exp_info_max_us"] = None

        twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, b""))
        kind, pushed_fields, pushed_msg = sim.pushed[-1]
        self.assertEqual(kind, "struct:UiResponseGetCameraExposureInfo")
        self.assertEqual(pushed_msg, msg_id)
        self.assertEqual(pushed_fields, {
            "result": 0,
            "exposureType": 1,
            "exposureTimeType": 1,
            "ispDigitalGainType": 1,
            "sensorDigitalGainType": 1,
            "sensorAnalogGainType": 1,
            "minExposureTimeUs": 100,
            "maxExposureTimeUs": 33000,
            "exposureTimeUs": 7000,
            "ispDigitalGain": 30,
            "sensorDigitalGain": 60,
            "sensorAnalogGain": 50,
        })

    def test_camera_image_enhance_wire_and_twin(self):
        msg_id = link.find_msg("MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST", exact=True)
        self.assertEqual(msg_id, 0x0304010A)

        req_raw = link.pack_struct("UiRequestAdjustCameraImageEnhance", {
            "enhanceType": 0,
            "strength": 50,
        }, header=False)
        self.assertEqual(len(req_raw), 2)
        self.assertEqual(req_raw, struct.pack("<BB", 0, 50))
        req_unpacked, req_end = link.unpack_struct("UiRequestAdjustCameraImageEnhance", req_raw, has_header=False)
        self.assertEqual(req_end, 2)
        self.assertEqual(req_unpacked, {"enhanceType": 0, "strength": 50})

        rsp_raw = link.pack_struct("UiResponseAdjustCameraImageEnhance", {"result": 0}, header=True)
        self.assertEqual(len(rsp_raw), 19)

        sim = _MemorySim()
        twin = DeviceTwin("bs7535", sim=sim, stdout_log=False)
        twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, req_raw))
        self.assertEqual(twin.state["vis_enhance_type"], 0)
        self.assertEqual(twin.state["vis_enhance_strength"], 50)
        self.assertEqual(sim.pushed[-1][0], "struct:UiResponseAdjustCameraImageEnhance")
        self.assertEqual(sim.pushed[-1][2], msg_id)

        auto_raw = link.pack_struct("UiRequestAdjustCameraImageEnhance", {
            "enhanceType": 1,
            "strength": 80,
        }, header=False)
        twin.handle_tx_frame(msg_id, link.ipc_frame(msg_id, auto_raw))
        self.assertEqual(twin.state["vis_enhance_type"], 1)
        self.assertEqual(twin.state["vis_enhance_strength"], 50)


if __name__ == "__main__":
    unittest.main()
