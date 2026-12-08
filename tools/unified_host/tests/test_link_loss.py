from __future__ import annotations

import unittest

from unified_host.product_adapter import LinkLostError, ProductAdapter


class _ResetSim:
    sock = object()
    port = 29341

    def __init__(self):
        self.killed = False

    def frame(self, _width, _height, timeout=0):
        raise ConnectionResetError(10054, "remote host closed the connection")

    def kill(self):
        self.killed = True


class LinkLossTests(unittest.TestCase):
    def test_frame_reset_disconnects_once_and_stops_further_io(self):
        events = []
        adapter = ProductAdapter("rg26c", emit=lambda kind, payload: events.append((kind, payload)))
        sim = _ResetSim()
        adapter.sim = sim
        try:
            with self.assertRaises(LinkLostError):
                adapter.fetch_frame({})
            self.assertIsNone(adapter.sim)
            self.assertTrue(sim.killed)
            self.assertFalse(adapter.state()["connected"])

            with self.assertRaises(LinkLostError):
                adapter.fetch_frame({})
            lost = [payload for kind, payload in events
                    if kind == "log" and payload.get("summary") == "simulator connection lost"]
            disconnected = [payload for kind, payload in events
                            if kind == "status" and payload.get("connected") is False]
            self.assertEqual(len(lost), 1)
            self.assertEqual(len(disconnected), 1)
        finally:
            adapter.close()


if __name__ == "__main__":
    unittest.main()
