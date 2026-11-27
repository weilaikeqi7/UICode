from __future__ import annotations

import json
import os
import unittest

from PySide6.QtGui import QImage
from PySide6.QtWidgets import QApplication

from unified_host.product_adapter import serialize_audit
from unified_host.widgets.canvas_view import CanvasView, flatten_audit, flatten_geo, node_rect


class CanvasParityTests(unittest.TestCase):
    def test_raw_geometry_uses_absolute_coordinates_and_root_paths(self):
        dump = {"roots": [{"name": "screen", "w": 1280, "h": 1024, "nodes": [{
            "p": "0", "cls": "obj", "x": 100, "y": 80, "rx": 10, "ry": 20,
            "w": 50, "h": 40, "kids": [{
                "p": "0/1", "cls": "label", "x": 110, "y": 90, "rx": 10, "ry": 10,
                "w": 20, "h": 10, "hidden": True, "text": "hidden",
            }],
        }]}]}
        visible = flatten_geo(dump)
        self.assertEqual([item["path"] for item in visible], ["screen/0"])
        self.assertEqual((visible[0]["x"], visible[0]["y"]), (100, 80))
        all_nodes = flatten_geo(dump, include_hidden=True)
        self.assertEqual([item["path"] for item in all_nodes],
                         ["screen/0", "screen/0/1"])
        self.assertEqual((all_nodes[1]["x"], all_nodes[1]["y"]), (110, 90))
        self.assertTrue(all_nodes[1]["hidden"])

    def test_canvas_can_switch_between_clipped_and_raw_rectangles(self):
        item = {"x": 10, "y": 20, "w": 100, "h": 80, "rect": [20, 30, 80, 70]}
        self.assertEqual(node_rect(item), (20.0, 30.0, 80.0, 70.0))
        self.assertEqual(node_rect(item, show_unclipped=True), (10.0, 20.0, 110.0, 100.0))
        normalized = flatten_audit({"nodes": [item]})
        self.assertEqual(node_rect(normalized[0]), (20.0, 30.0, 80.0, 70.0))

    def test_hidden_and_out_of_bounds_nodes_render_without_errors(self):
        os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
        app = QApplication.instance() or QApplication([])
        canvas = CanvasView()
        canvas.resize(640, 480)
        audit = {
            "canvas": {"w": 640, "h": 480, "fb_w": 640, "fb_h": 480,
                       "page_x": 0, "content_h": 480, "framed": False},
            "out_of_bounds": ["screen/0/2(obj) exceeds"],
            "nodes": [
                {"path": "screen/0/1", "root": "screen", "cls": "image",
                 "x": 20, "y": 20, "w": 80, "h": 60, "rect": [20, 20, 100, 80],
                 "depth": 1, "hidden": True, "text": ""},
                {"path": "screen/0/2", "root": "screen", "cls": "obj",
                 "x": 600, "y": 420, "w": 80, "h": 60, "rect": [600, 420, 680, 480],
                 "depth": 1, "hidden": False, "text": ""},
            ],
        }
        canvas.set_geo({}, audit)
        canvas.set_options(show_screen=False, show_wireframe=True,
                           show_hidden=True, show_unclipped=False)
        image = QImage(640, 480, QImage.Format_ARGB32)
        canvas.render(image)
        self.assertFalse(image.isNull())
        self.assertIsNotNone(app)

    def test_audit_nodes_are_serialized_instead_of_stringified(self):
        class Node:
            path = "screen/0/1"
            root_name = "screen"
            cls = "label"
            x, y, w, h = 110, 90, 20, 10
            rx, ry = 10, 10
            hidden = False
            text = "label"
            depth = 1
            parent = type("Parent", (), {"path": "screen/0"})()

        class Geo:
            @staticmethod
            def clipped_box(node):
                return (node.x, node.y, node.x + node.w, node.y + node.h), False

        audit = {"ok": True, "canvas": {"w": 1280, "h": 1024},
                 "out_of_bounds": [], "nodes": [Node()]}
        safe = serialize_audit(audit, Geo())
        self.assertEqual(safe["nodes"][0]["path"], "screen/0/1")
        self.assertEqual(safe["nodes"][0]["rect"], [110, 90, 130, 100])
        self.assertEqual(safe["nodes"][0]["parent_path"], "screen/0")
        json.dumps(safe)


if __name__ == "__main__":
    unittest.main()
