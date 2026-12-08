from __future__ import annotations

import unittest

from unified_host.product_adapter import ProductAdapter


def _adapter(product: str) -> ProductAdapter:
    return ProductAdapter(product, emit=lambda _kind, _payload: None)


class LaunchGeometryTests(unittest.TestCase):
    def test_rg26c_framed_canvas_uses_selected_schema_option(self):
        adapter = _adapter("rg26c")
        try:
            adapter.set_control("canvas", 1)
            args, _port = adapter._launch_args({})
            self.assertEqual(args[:6], ["-W", "960", "-H", "720", "-fb", "1280x720"])
            self.assertEqual(adapter.canvas, [960, 720, 1280, 720])
        finally:
            adapter.close()

    def test_rg26c_full_screen_canvas_omits_framebuffer_override(self):
        adapter = _adapter("rg26c")
        try:
            adapter.set_control("canvas", 0)
            args, _port = adapter._launch_args({})
            self.assertEqual(args[:4], ["-W", "1024", "-H", "768"])
            self.assertNotIn("-fb", args)
            self.assertEqual(adapter.canvas, [1024, 768, 1024, 768])
        finally:
            adapter.close()

    def test_explicit_geometry_params_override_selected_option(self):
        adapter = _adapter("rg26c")
        try:
            adapter.set_control("canvas", 1)
            geometry = adapter._launch_geometry(
                {"width": 800, "height": 600, "fb_width": 1600, "fb_height": 900})
            self.assertEqual(geometry, (800, 600, 1600, 900))
        finally:
            adapter.close()

    def test_products_without_canvas_option_keep_their_own_defaults(self):
        for product, expected in (("bs7535", (1280, 1024, 1280, 1024)),
                                  ("zk1756", (1024, 768, 1024, 768))):
            with self.subTest(product=product):
                adapter = _adapter(product)
                try:
                    self.assertEqual(adapter._launch_geometry({}), expected)
                finally:
                    adapter.close()


if __name__ == "__main__":
    unittest.main()
