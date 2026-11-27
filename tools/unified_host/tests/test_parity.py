from __future__ import annotations

import inspect
import unittest

from unified_host.product_adapter import ProductAdapter
from unified_host.products import get_product
from unified_host.schema import control_map, iter_controls, load_schema

EXPECTED = {
    "bs7535": {"left_tabs": 5, "left_controls": 113, "total_controls": 148,
               "wire_counts": (28, 72, 23)},
    "rg26c": {"left_tabs": 5, "left_controls": 111, "total_controls": 146,
              "wire_counts": (26, 45, 9)},
    "zk1756": {"left_tabs": 4, "left_controls": 25, "total_controls": 58,
               "wire_counts": (23, 48, 19)},
}


def left_control_count(schema):
    count = 0
    for tab in schema.get("left_tabs", []):
        count += len(tab.get("controls", []))
        for group in tab.get("groups", []):
            count += len(group.get("controls", []))
    return count


class ParityTests(unittest.TestCase):
    def test_schema_control_baselines(self):
        for key, expected in EXPECTED.items():
            with self.subTest(product=key):
                schema = load_schema(key)
                controls = list(iter_controls(schema))
                self.assertEqual(len(schema.get("left_tabs", [])), expected["left_tabs"])
                self.assertEqual(left_control_count(schema), expected["left_controls"])
                self.assertEqual(len(controls), expected["total_controls"])
                ids = [control["id"] for control in controls]
                self.assertEqual(len(ids), len(set(ids)))
                self.assertTrue(all(control.get("parity_id") == control["id"] for control in controls))

    def test_adapter_loads_the_matching_product_modules(self):
        # This specifically guards against same-named host_model/geo/run
        # modules leaking from a previously selected product.
        for key, expected in EXPECTED.items():
            with self.subTest(product=key):
                adapter = ProductAdapter(key, emit=lambda *args, **kwargs: None)
                try:
                    summary = adapter.model.coverage_summary()
                    totals = (summary["notify_total"], summary["req_total"], summary["rsp_total"])
                    self.assertEqual(totals, expected["wire_counts"])
                    self.assertEqual(get_product(key).wire_counts, expected["wire_counts"])
                finally:
                    adapter.close()

    def test_suite_entrypoints_accept_portable_launch_options(self):
        for key in EXPECTED:
            with self.subTest(product=key):
                adapter = ProductAdapter(key, emit=lambda *args, **kwargs: None)
                try:
                    parameters = inspect.signature(adapter.run.run_suite).parameters
                    self.assertIn("sim_cwd", parameters)
                    self.assertIn("sim_extra_args", parameters)
                finally:
                    adapter.close()

    def test_remote_escape_semantics_are_product_specific(self):
        bs = control_map(load_schema("bs7535"))
        rg = control_map(load_schema("rg26c"))
        zk = control_map(load_schema("zk1756"))
        self.assertIn("remote_esc", bs)
        self.assertIn("remote_close_all_menus", bs)
        self.assertIn("remote_close_menu", rg)
        self.assertNotIn("remote_esc", rg)
        self.assertIn("remote_escape", zk)
        self.assertIn("remote_close_all", zk)

    def test_product_specific_quirks_are_preserved(self):
        rg = control_map(load_schema("rg26c"))
        self.assertEqual([option["value"] for option in rg["language"]["options"]], [0, 1, 2, 3])
        self.assertEqual((rg["pseudo_color"]["min"], rg["pseudo_color"]["max"]), (0, 7))

        zk = control_map(load_schema("zk1756"))
        self.assertEqual(zk["album_path"]["default"], "ui/products/rg26c")
        self.assertEqual((zk["reticle_guns"]["default"], zk["reticle_styles"]["default"],
                          zk["reticle_colors"]["default"]), (4, 6, 5))

        bs = control_map(load_schema("bs7535"))
        self.assertEqual((bs["infrared_pseudo_color"]["min"],
                          bs["infrared_pseudo_color"]["max"]), (0, 14))


if __name__ == "__main__":
    unittest.main()
