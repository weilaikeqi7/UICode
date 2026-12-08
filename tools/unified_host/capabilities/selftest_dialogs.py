"""Self-test flow, LIFO dialog stack, and dynamic multi-language (RTL) capability."""

from __future__ import annotations

import time
from typing import Any

from .base import CapabilityPlugin, ctrl


class SelftestDialogsCapability(CapabilityPlugin):
    cap_id = "selftest_dialogs"
    title = "自检、弹窗与多语言"
    tab_id = "tab_selftest_i18n"
    tab_label = "自检/弹窗/状态"
    keywords = "自检 selftest 弹窗 关机确认 测距提示 dialog 语言 RTL 中文 英文 俄语 阿语 coverage"

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        self.selftest_sim = {"active": False, "idx": 0, "items": [0] * 7, "last_ts": 0.0}
        self._item_count = int(defaults.get("selftest_count", 6) or 6)

    def start_selftest_sim(self):
        if self.twin.sim is None:
            raise RuntimeError("simulator not connected")
        self.selftest_sim = {
            "active": True,
            "idx": 0,
            "items": [0] * 7,
            "last_ts": time.monotonic(),
        }
        return self.twin.send_notify("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 0,
            "selfItem": list(self.selftest_sim["items"]),
            "reserved": 0,
        })

    def tick(self, now: float) -> bool:
        if not (self.selftest_sim["active"] and (now - self.selftest_sim["last_ts"]) >= 0.6):
            return False
        self.selftest_sim["last_ts"] = now
        idx = int(self.selftest_sim["idx"])
        limit = min(7, self._item_count)
        if idx < limit:
            self.selftest_sim["items"][idx] = 1
            self.selftest_sim["idx"] = idx + 1
            done = self.selftest_sim["idx"] >= limit
            self.twin.send_notify("UiNotificationPeripheralSelfTestInfo", {
                "selfCheckState": 1 if done else 0,
                "selfItem": list(self.selftest_sim["items"]),
                "reserved": 0,
            })
            if done:
                self.selftest_sim["active"] = False
            return True
        self.selftest_sim["active"] = False
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        langs = self.twin.manifest.get("languages") or [{"id": 0, "label": "中文"}]
        lang_opts = [{"value": int(l["id"]), "label": "%s: %s" % (l["id"], l["label"])} for l in langs]
        lang_def = int((self.twin.manifest.get("launch") or {}).get("default_language", 0))
        kw = self.keywords

        item_opts = [{"value": 0, "label": "0: 进行"}, {"value": 1, "label": "1: 正常"}, {"value": 2, "label": "2: 异常"}]
        st_controls = [
            ctrl("selftest_state", "select", "总体自检状态", default=1,
                 options=[{"value": 0, "label": "0: 自检进行中"}, {"value": 1, "label": "1: 自检已完成"}],
                 keywords=kw),
        ]
        for idx in range(1, min(7, self._item_count) + 1):
            st_controls.append(
                ctrl("selftest_item_%d" % idx, "select", "自检项%d" % idx, default=1, options=item_opts, keywords=kw)
            )
        send_vals = {"selfCheckState": {"control": "selftest_state"}, "reserved": 0}
        items_ref = [{"control": "selftest_item_%d" % i} for i in range(1, min(7, self._item_count) + 1)]
        while len(items_ref) < 7:
            items_ref.append(1)
        send_vals["selfItem"] = items_ref
        st_controls.extend([
            ctrl("send_selftest", "button", "按上方各项状态推送自检通知", role="primary", keywords=kw,
                 action=[{"op": "notify", "struct": "UiNotificationPeripheralSelfTestInfo", "values": send_vals}]),
            ctrl("selftest_all_pass", "button", "一键：全部通过 (1s 切屏)", role="preset", keywords=kw,
                 action=[{"op": "notify", "struct": "UiNotificationPeripheralSelfTestInfo",
                          "values": {"selfCheckState": 1, "selfItem": [1] * 7, "reserved": 0}}]),
            ctrl("selftest_one_fail", "button", "一键：单项异常 (item2=异常)", role="preset", keywords=kw,
                 action=[{"op": "notify", "struct": "UiNotificationPeripheralSelfTestInfo",
                          "values": {"selfCheckState": 1, "selfItem": [1, 2, 1, 1, 1, 1, 1], "reserved": 0}}]),
            ctrl("selftest_step_sim", "button", "模拟逐步自检过程", role="preset", keywords=kw,
                 action=[{"op": "model", "method": "start_selftest_sim"}]),
        ])

        kw_dlg = "弹窗 对话框 关机 测距 格式化 阻塞 dialog"
        dialog_controls = [
            ctrl("dialog_type", "select", "弹窗类型", default=2,
                 options=[
                     {"value": 0, "label": "0: 撤销确认/关闭"},
                     {"value": 1, "label": "1: 正在格式化/阻塞提示"},
                     {"value": 2, "label": "2: 关机确认"},
                     {"value": 4, "label": "4: 测距冷却/状态提示"},
                 ], keywords=kw_dlg),
            ctrl("dialog_option", "spin", "弹窗选项 option", default=1, min=0, max=255, step=1, keywords=kw_dlg),
            ctrl("send_dialog", "button", "按上方参数下发弹窗通知", role="primary", keywords=kw_dlg,
                 action=[{"op": "notify", "struct": "UiNotificationDialogBoxDisplay",
                          "values": {"dialogType": {"control": "dialog_type"},
                                     "option": {"control": "dialog_option"}}}]),
            ctrl("dlg_shutdown_open", "button", "关机确认 (type=2, opt=1)", role="preset", keywords=kw_dlg,
                 action=[{"op": "notify", "struct": "UiNotificationDialogBoxDisplay",
                          "values": {"dialogType": 2, "option": 1}}]),
            ctrl("dlg_lrf_tip", "button", "测距提示 (type=4, opt=1)", role="preset", keywords=kw_dlg,
                 action=[{"op": "notify", "struct": "UiNotificationDialogBoxDisplay",
                          "values": {"dialogType": 4, "option": 1}}]),
            ctrl("dlg_dismiss", "button", "撤回/关闭弹窗 (type=0, opt=1)", role="preset", keywords=kw_dlg,
                 action=[{"op": "notify", "struct": "UiNotificationDialogBoxDisplay",
                          "values": {"dialogType": 0, "option": 1}}]),
        ]

        kw_lang = "语言 国际化 多语言 热切换 rtl language i18n"
        i18n_controls = [
            ctrl("hot_lang", "select", "目标语言", default=lang_def, options=lang_opts, keywords=kw_lang),
            ctrl("apply_hot_lang", "button", "按上方语言热切换界面", role="primary", keywords=kw_lang,
                 action=[{"op": "notify", "struct": "UiNotificationDeviceInitConfig",
                          "values": {"satelliteSystem": 0, "language": {"control": "hot_lang"},
                                     "hotTrackSwitch": 0, "targetRecognitionSwitch": 0}}]),
        ]

        diag_controls = [
            ctrl("selected_node_info", "entry", "选中控件几何", default="", readonly=True,
                 keywords="几何 坐标 node"),
            ctrl("coverage_json", "text", "协议覆盖矩阵", default="", source="coverage", keywords=kw),
            ctrl("model_state_json", "text", "主机业务状态快照", default="", source="state", keywords=kw),
        ]

        return [
            {
                "id": "grp_selftest",
                "label": "开机自检进度与结果 (PeripheralSelfTestInfo)",
                "description": "下发 MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO：完成且全项正常时 1s 自动切屏；存在异常项时弹出确定按钮并 60s 兜底",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": "自检 selftest",
                "controls": st_controls,
            },
            {
                "id": "grp_dialogs_i18n",
                "label": "全局弹窗栈控制 (DialogBoxDisplay)",
                "description": "下发 MSG_4_NOTIFY_DIALOG_BOX_DISP：验证关机确认(2)、测距提示(4)、格式化阻塞提示(1)及弹窗叠栈与撤回(0)",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_dlg,
                "controls": dialog_controls,
            },
            {
                "id": "grp_hot_i18n",
                "label": "动态热切换语言 (DeviceInitConfig)",
                "description": "下发 MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO：运行期实时切换界面语言与 RTL 排版",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_lang,
                "controls": i18n_controls,
            },
            {
                "id": "grp_diagnostics",
                "label": "覆盖矩阵与设备状态孪生",
                "description": "实时查看选中控件几何坐标、已覆盖协议清单及主机业务状态字典",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": "覆盖 状态 几何 诊断",
                "controls": diag_controls,
            },
        ]
