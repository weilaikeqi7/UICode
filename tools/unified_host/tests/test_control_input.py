from __future__ import annotations

import os
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PySide6.QtWidgets import QApplication, QWidget

from unified_host.widgets.controls import ControlBinding


def _app() -> QApplication:
    app = QApplication.instance()
    return app if app is not None else QApplication([])


class ControlInputTests(unittest.TestCase):
    def test_focused_entry_not_overwritten_by_poll_sync(self):
        app = _app()
        host = QWidget()
        changes = []
        binding = ControlBinding(
            {"id": "battery_percent", "type": "entry", "label": "电%:", "default": 86},
            on_action=lambda _cid: None,
            on_value=lambda cid, val: changes.append((cid, val)),
            parent=host,
        )
        host.show()
        binding.widget.setFocus()
        app.processEvents()

        binding.widget.setText("100")
        binding.widget.setModified(True)
        self.assertTrue(binding.is_editing())

        binding.set_value(86)
        self.assertEqual(binding.widget.text(), "100")

        binding.flush()
        self.assertEqual(changes, [("battery_percent", "100")])
        self.assertFalse(binding.widget.isModified())
        host.close()

    def test_check_button_text_hide_orphan_label(self):
        _app()
        host = QWidget()
        specs = [
            ({"id": "b1", "type": "button", "label": "发送", "action": []}, True),
            ({"id": "c1", "type": "check", "label": "自动递增", "default": False}, True),
            ({"id": "t1", "type": "text", "label": "详情", "default": ""}, True),
            ({"id": "e1", "type": "entry", "label": "电%:", "default": 86}, False),
        ]
        for spec, expected_hidden in specs:
            binding = ControlBinding(
                spec,
                on_action=lambda _cid: None,
                on_value=lambda _cid, _val: None,
                parent=host,
            )
            self.assertEqual(binding.label.isHidden(), expected_hidden, spec["id"])
        host.close()


class EntryCoercionTests(unittest.TestCase):
    def test_bs7535_entry_strings_coerce_and_pack(self):
        from unified_host.product_adapter import ProductAdapter

        adapter = ProductAdapter("bs7535", emit=lambda _k, _p: None)
        try:
            self.assertEqual(adapter.set_control("battery_percent", "100"), 100)
            self.assertIsInstance(adapter.values["battery_percent"], int)
            self.assertEqual(adapter.set_control("sd_percent", "75"), 75)
            self.assertEqual(adapter.set_control("sd_available_gb", "12.5"), 12.5)
            self.assertIsInstance(adapter.values["sd_available_gb"], float)
            self.assertEqual(adapter.set_control("external_power", "1"), 1)
            raw = adapter.link.pack_struct(
                "UiNotificationPeripheralRealTimeInfo",
                {
                    "sdPercent": adapter.values["sd_percent"],
                    "externalPower": adapter.values["external_power"],
                    "batteryPercent": adapter.values["battery_percent"],
                    "sdAvailableGB": adapter.values["sd_available_gb"],
                },
                header=True,
            )
            self.assertIsInstance(raw, bytes)
            self.assertGreater(len(raw), 18)
            self.assertEqual(adapter.set_control("battery_percent", "0xFF"), 255)
        finally:
            adapter.close()

    def test_pack_struct_coerces_rg26c_string_entries(self):
        from unified_host.product_adapter import ProductAdapter

        adapter = ProductAdapter("rg26c", emit=lambda _k, _p: None)
        try:
            adapter.set_control("zoom", "4.5")
            adapter.set_control("bad_pixel_default", "120")
            adapter.set_control("bad_pixel_count", "12")
            adapter.set_control("magnetic_declination", "-2.5")
            self.assertTrue(adapter.link.pack_struct(
                "UiNotificationVideoZoomInfo",
                {"zoomValue": adapter.values["zoom"], "precision": 1},
                header=True,
            ))
            self.assertTrue(adapter.link.pack_struct(
                "UiNotificationInfraredBadPixelThreshold",
                {"defaultValue": adapter.values["bad_pixel_default"], "minValue": 0, "maxValue": 1000},
                header=True,
            ))
            self.assertTrue(adapter.link.pack_struct(
                "UiNotificationInfraredBadPixelCount",
                {"badPixelCount": adapter.values["bad_pixel_count"]},
                header=True,
            ))
            self.assertTrue(adapter.link.pack_struct(
                "UiNotificationInitialMagneticDeclination",
                {"magneticDeclination": adapter.values["magnetic_declination"]},
                header=True,
            ))
        finally:
            adapter.close()


if __name__ == "__main__":
    unittest.main()
