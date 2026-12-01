from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path

_GEO_PATH = (Path(__file__).resolve().parents[1] / "product_hosts" / "rg26c_host" / "geo.py")
_SPEC = importlib.util.spec_from_file_location("rg26c_geo_test", _GEO_PATH)
geo = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(geo)


def _bottom_bar_dump(image_size: int) -> dict:
    return {
        "roots": [{
            "name": "top", "x": 0, "y": 0, "w": 1280, "h": 720,
            "nodes": [{
                "p": "5", "cls": "obj", "x": 160, "y": 672, "w": 960, "h": 48,
                "rx": 160, "ry": 672, "hidden": False, "text": "",
                "kids": [{
                    "p": "0", "cls": "image", "x": 216, "y": 672,
                    "w": image_size, "h": image_size, "rx": 56, "ry": 0,
                    "hidden": False, "text": "", "kids": [],
                }],
            }],
        }],
    }


class Rg26cBottomBarGeometryTests(unittest.TestCase):
    def test_49px_pressed_icon_is_clipped_by_48px_bottom_bar(self):
        _roots, flat, error = geo.load(_bottom_bar_dump(49))
        self.assertIsNone(error)
        image = next(node for node in flat if node.cls == "image")
        rect, clipped = geo.clipped_box(image)
        self.assertTrue(clipped)
        self.assertEqual(rect, (216, 672, 265, 720))

        audit = geo.audit_geometry(_bottom_bar_dump(49), canvas_w=960, canvas_h=720,
                                   fb_w=1280, fb_h=720)
        self.assertFalse([item for item in audit["errors"] if "out_of_bounds" in item])


if __name__ == "__main__":
    unittest.main()
