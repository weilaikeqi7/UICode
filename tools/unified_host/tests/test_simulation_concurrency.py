from __future__ import annotations

import threading
import time
import unittest

from unified_host.product_adapter import ProductAdapter


class _MockSim:
    """Thread-safe check harness that asserts all socket I/O is serialized."""

    sock = object()
    port = 29342

    def __init__(self, tx_queue=None):
        self._busy = threading.Lock()
        self.overlap_detected = False
        self.pushed = []
        self.tx_queue = list(tx_queue or [])
        self.frame_calls = 0

    def _enter_io(self):
        if not self._busy.acquire(blocking=False):
            self.overlap_detected = True
            self._busy.acquire()

    def push_struct(self, struct_name, vals, msg_type=None, strict=True):
        self._enter_io()
        try:
            # Small sleep widens the window that previously triggered the
            # _lock / _io_lock ABBA deadlock against fetch_frame().
            time.sleep(0.005)
            self.pushed.append((struct_name, dict(vals), msg_type))
            return True, "ok"
        finally:
            self._busy.release()

    def poll_tx_nonblocking(self):
        self._enter_io()
        try:
            items = list(self.tx_queue)
            self.tx_queue.clear()
            return items
        finally:
            self._busy.release()

    def geo(self):
        self._enter_io()
        try:
            time.sleep(0.003)
            return {
                "roots": [
                    {"name": "screen", "x": 0, "y": 0, "w": 1280, "h": 1024, "nodes": []},
                    {"name": "sys", "x": 0, "y": 0, "w": 1280, "h": 1024, "nodes": []},
                    {"name": "top", "x": 0, "y": 0, "w": 1280, "h": 1024, "nodes": []},
                ],
                "nodes_used": 0,
            }
        finally:
            self._busy.release()

    def state(self):
        self._enter_io()
        try:
            return {"recording_visible": True}
        finally:
            self._busy.release()

    def frame(self, width, height, timeout=3.0):
        self._enter_io()
        try:
            time.sleep(0.005)
            self.frame_calls += 1
            return ("P6\n%d %d\n255\n" % (width, height)).encode("ascii") + (b"\x00" * (width * height * 3))
        finally:
            self._busy.release()

    def stop(self, graceful=True):
        self._enter_io()
        try:
            pass
        finally:
            self._busy.release()


class SimulationConcurrencyTests(unittest.TestCase):
    def test_tick_simulations_and_fetch_frame_never_deadlock(self):
        """Regression for ABBA deadlock between _tick_simulations_once() and fetch_frame()."""
        events = []
        adapter = ProductAdapter("bs7535", emit=lambda kind, payload: events.append((kind, payload)))
        sim = _MockSim()
        adapter.sim = sim
        adapter.model.attach(sim)
        adapter.model.closed_loop = True
        try:
            # Start recording simulation and make each tick immediately due.
            adapter.model._start_record_sim()
            errors = []
            stop = threading.Event()

            def frame_worker():
                try:
                    for _ in range(40):
                        adapter.fetch_frame({"width": 64, "height": 64})
                        adapter.state()
                except Exception as exc:
                    errors.append(exc)
                finally:
                    stop.set()

            def tick_worker():
                try:
                    sec = 0
                    while not stop.is_set():
                        # Advance virtual start_ts so every tick emits the next second
                        # and triggers adapter.inspect() while fetch_frame() runs.
                        sec += 1
                        with adapter._lock:
                            adapter.model.record_sim["start_ts"] = time.monotonic() - sec - 0.1
                        adapter._tick_simulations_once()
                except Exception as exc:
                    errors.append(exc)

            t1 = threading.Thread(target=frame_worker, daemon=True)
            t2 = threading.Thread(target=tick_worker, daemon=True)
            t1.start()
            t2.start()
            t1.join(timeout=5.0)
            t2.join(timeout=5.0)

            self.assertFalse(t1.is_alive(), "fetch_frame thread deadlocked")
            self.assertFalse(t2.is_alive(), "simulation tick thread deadlocked")
            self.assertEqual(errors, [])
            self.assertFalse(sim.overlap_detected, "concurrent socket I/O detected")
            self.assertEqual(sim.frame_calls, 40)

            rec_counts = [
                vals["countUpTime"]
                for struct_name, vals, _ in sim.pushed
                if struct_name == "UiNotificationRecordStatus"
            ]
            self.assertGreaterEqual(len(rec_counts), 4)
            self.assertEqual(rec_counts[0], 0)
            self.assertEqual(rec_counts, sorted(rec_counts))
            self.assertEqual(len(set(rec_counts)), len(rec_counts))
        finally:
            adapter.close()

    def test_record_sim_monotonic_and_resets_on_detach(self):
        adapter = ProductAdapter("bs7535", emit=lambda *_: None)
        sim = _MockSim()
        adapter.sim = sim
        adapter.model.attach(sim)
        adapter.model.closed_loop = True
        try:
            adapter.model._start_record_sim()
            base = adapter.model.record_sim["start_ts"]
            # Simulate 300ms jitter ticks across 3.5 seconds; should emit 1, 2, 3 exactly once each.
            for offset in (0.3, 0.6, 0.9, 1.05, 1.35, 1.95, 2.1, 2.7, 3.05, 3.35):
                adapter.model.record_sim["start_ts"] = time.monotonic() - offset
                adapter.model.tick_simulations()

            rec_counts = [
                vals["countUpTime"]
                for struct_name, vals, _ in sim.pushed
                if struct_name == "UiNotificationRecordStatus"
            ]
            self.assertEqual(rec_counts, [0, 1, 2, 3])

            adapter.model.attach(None)
            self.assertFalse(adapter.model.record_sim["active"])
            self.assertEqual(adapter.model.record_sim["last_sec"], -1)
            self.assertFalse(adapter.model.capture_sim["active"])
        finally:
            adapter.close()

    def test_tick_simulations_polls_pending_tx_requests(self):
        """A recording request initiated from the simulator window is handled on the next tick."""
        adapter = ProductAdapter("bs7535", emit=lambda *_: None)
        mid = adapter.link.find_msg("MSG_4_REQ_RES_RECORD_MEDIA_FILE", exact=True)
        raw = adapter.link.ipc_frame(
            mid,
            adapter.link.pack_struct("UiRequestRecordMediaFile", {"recordSwitch": 1}, header=False),
        )
        sim = _MockSim(tx_queue=[(mid, raw)])
        adapter.sim = sim
        adapter.model.attach(sim)
        adapter.model.auto_reply = True
        adapter.model.closed_loop = True
        try:
            adapter._tick_simulations_once()
            self.assertTrue(adapter.model.record_sim["active"])
            self.assertEqual(adapter.model.record_sim["last_sec"], 0)
            pushed_structs = [name for name, _, _ in sim.pushed]
            self.assertIn("UiNotificationRecordStatus", pushed_structs)
            self.assertIn("UiResponseRecordMediaFile", pushed_structs)
        finally:
            adapter.close()


if __name__ == "__main__":
    unittest.main()
