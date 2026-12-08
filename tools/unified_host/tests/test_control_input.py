from __future__ import annotations

import os
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PySide6.QtCore import QPoint, QPointF, Qt
from PySide6.QtGui import QWheelEvent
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

    def test_wheel_does_not_change_select_spin_or_slider(self):
        app = _app()
        host = QWidget()
        changes = []

        def _make(spec):
            return ControlBinding(
                spec,
                on_action=lambda _cid: None,
                on_value=lambda cid, val: changes.append((cid, val)),
                parent=host,
            )

        sel = _make({
            "id": "result_code", "type": "select", "label": "应答 Result", "default": 0,
            "options": [
                {"value": 0, "label": "0: 成功"},
                {"value": 1, "label": "1: 失败"},
                {"value": 2, "label": "2: 忙/超时"},
            ],
        })
        spin_i = _make({"id": "port", "type": "spin", "label": "端口", "default": 29341, "min": 1024, "max": 65535, "step": 1})
        spin_f = _make({"id": "zoom", "type": "spin", "label": "变倍", "default": 1.0, "min": 1.0, "max": 8.0, "step": 0.5})
        sld = _make({"id": "sld", "type": "slider", "label": "亮度", "default": 50, "min": 0, "max": 100, "step": 1})
        host.show()

        def _wheel(widget):
            ev = QWheelEvent(
                QPointF(5, 5), widget.mapToGlobal(QPointF(5, 5)),
                QPoint(0, 0), QPoint(0, -120),
                Qt.NoButton, Qt.NoModifier, Qt.NoScrollPhase, False,
            )
            widget.setFocus()
            app.processEvents()
            QApplication.sendEvent(widget, ev)
            return ev

        for binding in (sel, spin_i, spin_f, sld):
            ev = _wheel(binding.widget)
            self.assertFalse(ev.isAccepted(), binding.control_id)

        self.assertEqual(sel.widget.currentData(), 0)
        self.assertEqual(spin_i.widget.value(), 29341)
        self.assertEqual(spin_f.widget.value(), 1.0)
        self.assertEqual(sld.widget.value(), 50)
        self.assertEqual(changes, [])
        host.close()

        from unified_host.main_window import MainWindow

        win = MainWindow("bs7535")
        try:
            res_binding = win.bindings["result_code"]
            ev_res = _wheel(res_binding.widget)
            self.assertFalse(ev_res.isAccepted())
            self.assertEqual(res_binding.widget.currentData(), 0)

            ev_prod = _wheel(win.product_selector)
            self.assertFalse(ev_prod.isAccepted())
            self.assertEqual(win.current_product, "bs7535")
        finally:
            win.close()
            app.processEvents()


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

    def test_power_cards_gating_layout_and_search_sync(self):
        from unified_host.schema import build_schema, control_map
        from unified_host.widgets.sections import SectionCard
        from unified_host.main_window import MainWindow

        rg_schema = build_schema("rg26c")
        rg_groups = {g["id"]: g for t in rg_schema["left_tabs"] for g in t.get("groups", [])}
        self.assertIn("grp_ext_battery", rg_groups)
        self.assertNotIn("grp_battery_display_mode", rg_groups)
        rg_cids = {c["id"] for c in rg_groups["grp_ext_battery"]["controls"]}
        self.assertTrue({"ext_bat_type", "ext_bat_id", "ext_bat_percent",
                         "send_ext_battery", "send_ext_bat1", "send_ext_bat2"}.issubset(rg_cids))
        self.assertNotIn("battery_display_mode", control_map(rg_schema))

        bs_schema = build_schema("bs7535")
        bs_groups = {g["id"]: g for t in bs_schema["left_tabs"] for g in t.get("groups", [])}
        self.assertIn("grp_battery_display_mode", bs_groups)
        self.assertNotIn("grp_ext_battery", bs_groups)

        # Verify SectionCard layout order: input < primary < preset (vertical y)
        app = _app()
        bindings = {}
        card = SectionCard(
            rg_groups["grp_ext_battery"]["label"],
            rg_groups["grp_ext_battery"]["controls"],
            lambda _cid: None, lambda _cid, _val: None,
            bindings, columns=2,
            description=rg_groups["grp_ext_battery"].get("description", ""),
        )
        card.resize(460, 400)
        card.show()
        app.processEvents()
        y_input = bindings["ext_bat_percent"].widget.mapTo(card, QPoint(0, 0)).y()
        y_primary = bindings["send_ext_battery"].widget.mapTo(card, QPoint(0, 0)).y()
        y_preset = bindings["send_ext_bat1"].widget.mapTo(card, QPoint(0, 0)).y()
        self.assertLess(y_input, y_primary)
        self.assertLess(y_primary, y_preset)
        card.close()

        # Verify MainWindow grouped search results & bidirectional control sync
        win = MainWindow("rg26c")
        try:
            win.launch_panel.search_input.setText("电量")
            app.processEvents()
            self.assertIsNotNone(win.search_page)
            cards = win.search_page.findChildren(SectionCard)
            self.assertGreaterEqual(len(cards), 2)
            self.assertIn("ext_bat_percent", win.search_page.bindings)
            win.search_page.bindings["ext_bat_percent"].widget.setValue(42)
            app.processEvents()
            self.assertEqual(win.bindings["ext_bat_percent"].widget.value(), 42)
        finally:
            win.close()
            app.processEvents()

    def test_all_products_card_ux_parity_and_gating(self):
        from unified_host.schema import build_schema

        schemas = {pid: build_schema(pid) for pid in ("bs7535", "rg26c", "zk1756")}
        input_types = {"entry", "spin", "select", "slider", "check"}
        for pid, sc in schemas.items():
            for tab in sc.get("left_tabs", []):
                for grp in tab.get("groups", []):
                    self.assertTrue(
                        str(grp.get("description", "")).strip(),
                        f"{pid}:{grp.get('id')} missing card description",
                    )
                    ctrls = grp.get("controls", [])
                    if any(c.get("type") in input_types for c in ctrls):
                        primaries = [c for c in ctrls if c.get("type") == "button" and c.get("role") == "primary"]
                        self.assertLessEqual(
                            len(primaries), 1,
                            f"{pid}:{grp.get('id')} has multiple primary submit buttons: {primaries}",
                        )

        rg_gids = {g["id"] for t in schemas["rg26c"]["left_tabs"] for g in t.get("groups", [])}
        self.assertTrue({"grp_power_sd", "grp_ext_battery", "grp_ptz", "grp_dialogs_i18n", "grp_hot_i18n"}.issubset(rg_gids))
        self.assertTrue({"grp_osd_switch", "grp_wireless_status", "grp_battery_display_mode"}.isdisjoint(rg_gids))

        zk_gids = {g["id"] for t in schemas["zk1756"]["left_tabs"] for g in t.get("groups", [])}
        self.assertTrue({"grp_osd_switch", "grp_wireless_status", "grp_reticle", "grp_record"}.issubset(zk_gids))
        self.assertTrue({"grp_observe_mode", "grp_lrf_countdown", "grp_ext_battery"}.isdisjoint(zk_gids))

    def test_bs7535_camera_exposure_card_gating_and_sync(self):
        from unified_host.product_adapter import ProductAdapter
        from unified_host.schema import build_schema
        from unified_host.widgets.sections import SectionCard

        bs_schema = build_schema("bs7535")
        bs_groups = {g["id"]: g for t in bs_schema["left_tabs"] for g in t.get("groups", [])}
        self.assertIn("grp_camera_exposure", bs_groups)
        for peer in ("rg26c", "zk1756"):
            peer_groups = {g["id"] for t in build_schema(peer)["left_tabs"] for g in t.get("groups", [])}
            self.assertNotIn("grp_camera_exposure", peer_groups)

        exp_group = bs_groups["grp_camera_exposure"]
        app = _app()
        bindings = {}
        card = SectionCard(
            exp_group["label"],
            exp_group["controls"],
            lambda _cid: None, lambda _cid, _val: None,
            bindings, columns=2,
            description=exp_group.get("description", ""),
        )
        card.resize(460, 480)
        card.show()
        app.processEvents()
        y_input = bindings["cam_exposure_us"].widget.mapTo(card, QPoint(0, 0)).y()
        y_primary = bindings["apply_camera_exposure"].widget.mapTo(card, QPoint(0, 0)).y()
        y_preset = bindings["preset_exp_segmented"].widget.mapTo(card, QPoint(0, 0)).y()
        self.assertLess(y_input, y_primary)
        self.assertLess(y_primary, y_preset)
        card.close()

        adapter = ProductAdapter("bs7535", emit=lambda _k, _p: None)
        try:
            res_dis = adapter.execute_action("preset_exp_segmented")
            self.assertTrue(res_dis["ok"])
            self.assertFalse(res_dis["results"][0]["result"]["pushed"])
            self.assertEqual(adapter.model.state["ae_auto"], 0)
            self.assertEqual(adapter.model.state["exposure_us"], 7000)
            self.assertEqual(adapter.model.state["min_exposure_us"], 2000)
            self.assertEqual(adapter.model.state["max_exposure_us"], 250000)
            self.assertEqual(adapter.model.state["isp_dgain"], 40)
            self.assertEqual(adapter.model.state["sensor_dgain"], 60)
            self.assertEqual(adapter.model.state["sensor_again"], 80)
            self.assertEqual(adapter.values["cam_exposure_us"], 7000)
            self.assertEqual(adapter.values["cam_max_exposure_us"], 250000)
            self.assertEqual(adapter.values["cam_isp_dgain"], 40)
            self.assertEqual(adapter.values["cam_exp_time_auto"], 0)

            res_mix = adapter.execute_action("preset_exp_mix_time_only")
            self.assertTrue(res_mix["ok"])
            self.assertEqual(adapter.model.state["ae_auto"], 0)
            self.assertEqual(adapter.model.state["exposure_time_type"], 0)
            self.assertEqual(adapter.model.state["isp_dgain_type"], 1)
            self.assertEqual(adapter.values["cam_isp_dgain_auto"], 1)

            class _FakeSim:
                sock = None

                def __init__(self):
                    self.pushed = []

                def push_struct(self, name, values=None, msg_type=None, strict=True, clamp_bounds=False):
                    self.pushed.append((name, dict(values or {}), msg_type))
                    return True, ""

            sim = _FakeSim()
            sim.sock = object()
            adapter.sim = sim
            adapter.model.attach(sim)
            adapter.set_control("cam_ae_auto", "0")
            adapter.set_control("cam_exp_time_auto", "0")
            adapter.set_control("cam_isp_dgain_auto", "1")
            adapter.set_control("cam_exposure_us", "150000")
            adapter.set_control("cam_min_exposure_us", "0")
            adapter.set_control("cam_max_exposure_us", "0")
            res_conn = adapter.execute_action("apply_camera_exposure")
            self.assertTrue(res_conn["results"][0]["result"]["pushed"])
            self.assertEqual(len(sim.pushed), 1)
            self.assertEqual(sim.pushed[0][0], "UiResponseGetCameraExposureInfo")
            self.assertEqual(sim.pushed[0][1]["exposureType"], 0)
            self.assertEqual(sim.pushed[0][1]["exposureTimeType"], 0)
            self.assertEqual(sim.pushed[0][1]["ispDigitalGainType"], 1)
            self.assertEqual(sim.pushed[0][1]["minExposureTimeUs"], 0)
            self.assertEqual(sim.pushed[0][1]["maxExposureTimeUs"], 0)
            self.assertEqual(sim.pushed[0][1]["exposureTimeUs"], 150000)
            # 0 invalid keeps previously stored boot/preset limits intact
            self.assertEqual(adapter.model.state["min_exposure_us"], 2000)
            self.assertEqual(adapter.model.state["max_exposure_us"], 250000)
        finally:
            adapter.sim = None
            adapter.model.attach(None)
            adapter.close()


if __name__ == "__main__":
    unittest.main()
