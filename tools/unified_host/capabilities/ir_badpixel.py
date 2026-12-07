"""IR bad-pixel calibration, hot-pixel repair & SD NUC capability plugin."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class IrBadPixelCapability(CapabilityPlugin):
    cap_id = "ir_badpixel"
    title = "红外坏点与热像素"
    tab_id = "tab_ir_reticle"
    tab_label = "红外/分划"
    keywords = "坏点 热像素 阈值 NUC 校正 threshold bad_pixel"
    handled_requests = (
        "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA",
        "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL",
        "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD",
        "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE",
        "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE",
        "MSG_4_REQ_RES_INFRARED_SD_NUC",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("bad_pixel_count", 5)
        state.setdefault("bad_pixel_thresh", 120)
        state.setdefault("bp_threshold", 120)
        state.setdefault("hot_pixel_val", 12)
        state.setdefault("nuc_op", 0)
        state.setdefault("ir_cap", {
            "supportsManualNuc": 1,
            "supportsAutoNuc": 1,
            "supportsTwoPointNuc": 1,
            "supportsManualBadPixelRemoval": 1,
            "supportsAutoBadPixelRemoval": 1,
            "supportsHotPixelRepair": 1,
        })

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD":
            thresh = int(fields.get("threshold", st["bad_pixel_thresh"]))
            st["bad_pixel_thresh"] = thresh
            st["bp_threshold"] = thresh
            st["bad_pixel_count"] = max(0, (300 - min(300, thresh)) // 30)
            return "坏点阈值=%d -> 坏点数=%d" % (thresh, st["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL":
            op_type = int(fields.get("operationType", 0))
            bp_op = int(fields.get("badPixelOperation", 0))
            if op_type == 3 and bp_op == 1:
                st["bad_pixel_count"] = int(st["bad_pixel_count"]) + 1
            return "手动去坏点 op=%d count=%d" % (op_type, st["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            op = int(fields.get("opType", 0))
            if op == 0:
                st["bad_pixel_count"] = 0
            elif op == 1:
                st["bad_pixel_count"] = max(0, int(st["bad_pixel_count"]) - 1) if self.twin.manifest_id != "zk1756" else 3
            return "坏点操作 op=%d count=%d" % (op, st["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            op = int(fields.get("opType", 0))
            if op == 0:
                st["hot_pixel_val"] = 0
            elif op == 1:
                st["hot_pixel_val"] = 8 if self.twin.manifest_id == "bs7535" else 12
            elif op == 2:
                st["hot_pixel_val"] = max(12, int(st["hot_pixel_val"]))
            return "热像素操作 op=%d val=%d" % (op, st["hot_pixel_val"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_SD_NUC":
            st["nuc_op"] = int(fields.get("operationType", 0))
            return "NUC op=%d" % st["nuc_op"]
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA":
            ic = st["ir_cap"]
            self.twin.send_response_struct(msg_name, "UiResponseGetPeripheralInfraredModuleParameters", {
                "result": res_u8, **{k: int(v) for k, v in ic.items()},
            })
            if self.twin.closed_loop and res == 0:
                self.twin.send_notify("UiNotificationInfraredBadPixelThreshold", {
                    "minValue": 0, "maxValue": 1000, "defaultValue": int(st["bad_pixel_thresh"]),
                })
                self.twin.send_notify("UiNotificationInfraredBadPixelCount", {
                    "badPixelCount": int(st["bad_pixel_count"]),
                })
                self.twin.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
                    "value": int(st["hot_pixel_val"]),
                })
            return True
        if msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            self.twin.send_response_struct(msg_name, "UiResponseInfraredBadPixelOperate", {
                "result": res_u8, "opType": int(fields.get("opType", 0)),
            })
            if self.twin.closed_loop and res == 0:
                self.twin.send_notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": int(st["bad_pixel_count"])})
            return True
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            self.twin.send_response_struct(msg_name, "UiResponseInfraredHotPixelRepair", {
                "result": res_u8, "opType": int(fields.get("opType", 0)),
            })
            if self.twin.closed_loop and res == 0:
                self.twin.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {"value": int(st["hot_pixel_val"])})
            return True
        return False

    def closed_loop_notify(self, msg_name: str, fields: dict[str, Any]) -> None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD":
            self.twin.send_notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": int(st["bad_pixel_count"])})
        elif msg_name == "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL":
            if int(fields.get("operationType", 0)) == 3 and int(fields.get("badPixelOperation", 0)) == 1:
                self.twin.send_notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": int(st["bad_pixel_count"])})

    def ui_groups(self) -> list[dict[str, Any]]:
        kw = self.keywords
        return [
            {
                "id": "grp_ir_badpixel",
                "label": "红外坏点阈值范围 (BadPixelThreshold)",
                "description": "下发 MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD：设定坏点阈值区间 (0~1000) 及当前默认值",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw + " 阈值",
                "controls": [
                    ctrl("bad_pixel_default", "entry", "默认阈值 (0~1000)", default=120, min=0, max=1000, keywords=kw),
                    ctrl("send_bad_pixel_thresh", "button", "按上方阈值推送坏点范围", role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredBadPixelThreshold",
                                  "values": {"minValue": 0, "maxValue": 1000, "defaultValue": {"control": "bad_pixel_default"}}}]),
                ],
            },
            {
                "id": "grp_ir_badpixel_count",
                "label": "红外坏点当前数量 (BadPixelCount)",
                "description": "下发 MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM：刷新坏点面板当前坏点计数",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw + " 数量 计数",
                "controls": [
                    ctrl("bad_pixel_count", "entry", "坏点数量", default=5, min=0, max=99999, keywords=kw),
                    ctrl("send_bad_pixel_count", "button", "按上方数量推送坏点计数", role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredBadPixelCount",
                                  "values": {"badPixelCount": {"control": "bad_pixel_count"}}}]),
                ],
            },
        ]
