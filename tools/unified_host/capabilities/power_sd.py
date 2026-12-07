"""Power & SD storage capability plugin (0x0403 / 0x0404 / UserCommonConfig battery display)."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class PowerSdCapability(CapabilityPlugin):
    cap_id = "power_sd"
    title = "电源与 SD 存储"
    tab_id = "tab_power_osd"
    tab_label = "电源/显示"
    keywords = "电量 电池 百分比 图标 外电 外接 设备 上位机 后备电源 SD 存储 钳位 255 battery"

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("battery_percent", 86)
        state.setdefault("battery_display_mode", 1)
        state.setdefault("ext_power", 0)
        state.setdefault("sd_percent", 62)
        state.setdefault("sd_avail_gb", 30.1)
        state.setdefault("ext_bat_type", 1)
        state.setdefault("ext_bat_id", 0)
        state.setdefault("ext_bat_percent", 72)
        state.setdefault("ext_bat1", 72)
        state.setdefault("ext_bat2", 90)

    def ui_groups(self) -> list[dict[str, Any]]:
        st = self.manifest.get("defaults", {}).get("state", {})
        bat_def = int(st.get("battery_percent", 86))
        sd_def = int(st.get("sd_percent", 62))
        gb_def = float(st.get("sd_avail_gb", 30.1))
        ext_def = int(st.get("ext_power", 0))
        bat_mode_def = int(st.get("battery_display_mode", 1))
        kw = self.keywords
        kw_rt = kw + " 实时 3.7.1.4 0x0403"
        kw_ext = kw + " 外接 外设 3.7.1.5 0x0404 上位机 后备电源"

        groups: list[dict[str, Any]] = []

        # Card 1: 3.7.1.4 外设实时信息 (本机电量 + 外电 + SD 卡)
        groups.append({
            "id": "grp_power_sd",
            "label": "3.7.1.4 外设实时信息 · 本机电量与 SD 卡 (0x0403)",
            "description": "下发 MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO：更新主状态栏电池图标与 SD 卡剩余容量（电量 >100 测板端钳位，SD 可用比例 <10% 标红）",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw_rt,
            "controls": [
                ctrl(
                    "battery_percent", "entry", "本机电量 % (0~255)", default=bat_def, min=0, max=255,
                    keywords=kw_rt, note="0~100 正常；101~255 测试板端钳位为 100%",
                ),
                ctrl(
                    "external_power", "select", "供电方式", default=ext_def,
                    options=[{"value": 0, "label": "0: 电池供电"}, {"value": 1, "label": "1: 外接电源"}],
                    keywords=kw_rt, note="0=内部电池供电（按电量分档显示图标）；1=外接电源（显示充电/外电图标）",
                ),
                ctrl(
                    "sd_percent", "entry", "SD 可用比例 %", default=sd_def, min=0, max=100,
                    keywords=kw_rt, note="协议 3.7.1.4 SD 卡可用容量百分比（<10% 标红）",
                ),
                ctrl(
                    "sd_available_gb", "entry", "SD 可用容量 (GB)", default=gb_def, min=0.0, max=4096.0,
                    keywords=kw_rt,
                ),
                ctrl(
                    "send_realtime_pwr", "button", "按上方参数发送 3.7.1.4 实时信息",
                    role="primary", keywords=kw_rt,
                    action=[{
                        "op": "notify",
                        "struct": "UiNotificationPeripheralRealTimeInfo",
                        "values": {
                            "sdPercent": {"control": "sd_percent"},
                            "externalPower": {"control": "external_power"},
                            "batteryPercent": {"control": "battery_percent"},
                            "sdAvailableGB": {"control": "sd_available_gb"},
                        },
                    }],
                ),
                ctrl(
                    "low_battery_8", "button", "低电告警 · 8% 电池",
                    role="preset", keywords=kw_rt + " 告警",
                    action=[{
                        "op": "notify",
                        "struct": "UiNotificationPeripheralRealTimeInfo",
                        "values": {
                            "sdPercent": {"control": "sd_percent"},
                            "externalPower": 0,
                            "batteryPercent": 8,
                            "sdAvailableGB": {"control": "sd_available_gb"},
                        },
                    }],
                ),
                ctrl(
                    "ext_power_restore", "button", "外电恢复 · 86% 外电",
                    role="preset", keywords=kw_rt,
                    action=[{
                        "op": "notify",
                        "struct": "UiNotificationPeripheralRealTimeInfo",
                        "values": {
                            "sdPercent": {"control": "sd_percent"},
                            "externalPower": 1,
                            "batteryPercent": 86,
                            "sdAvailableGB": {"control": "sd_available_gb"},
                        },
                    }],
                ),
                ctrl(
                    "clamp_battery_255", "button", "越界钳位 · 电量 255",
                    role="preset", keywords=kw_rt + " 越界 255",
                    action=[{
                        "op": "notify",
                        "struct": "UiNotificationPeripheralRealTimeInfo",
                        "values": {
                            "sdPercent": {"control": "sd_percent"},
                            "externalPower": 0,
                            "batteryPercent": 255,
                            "sdAvailableGB": {"control": "sd_available_gb"},
                        },
                    }],
                ),
            ],
        })

        # Card 2: 3.7.1.5 外设电量信息 (仅产品支持该消息时挂载，如 RG26C)
        cov_notifs = set((self.manifest.get("coverage") or {}).get("notifications") or ())
        if self.twin.manifest_id == "rg26c" or "MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO" in cov_notifs:
            groups.append({
                "id": "grp_ext_battery",
                "label": "3.7.1.5 外设电量信息 · 外接设备 (0x0404)",
                "description": "下发 MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO：1=上位机(右上角外接电池1) / 2=后备电源(外接电池2) / 0=观测仪(RG26C 忽略，本机电量请用上方 3.7.1.4)；收到 1/2 后常显",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_ext,
                "controls": [
                    ctrl(
                        "ext_bat_type", "select", "设备类型", default=1,
                        options=[
                            {"value": 0, "label": "0: 观测仪 (RG26C 忽略)"},
                            {"value": 1, "label": "1: 上位机 (外接电池1)"},
                            {"value": 2, "label": "2: 后备电源 (外接电池2)"},
                        ],
                        keywords=kw_ext,
                    ),
                    ctrl(
                        "ext_bat_id", "spin", "设备编号 (默认0)", default=0, min=0, max=255, step=1,
                        keywords=kw_ext, note="协议字段 deviceId，默认 0；当前 RG26C 固件未区分编号",
                    ),
                    ctrl(
                        "ext_bat_percent", "spin", "剩余电量 % (0~100)", default=72, min=0, max=100, step=1,
                        keywords=kw_ext,
                    ),
                    ctrl(
                        "send_ext_battery", "button", "按上方参数发送 3.7.1.5 外设电量",
                        role="primary", keywords=kw_ext,
                        action=[{
                            "op": "notify",
                            "struct": "UiNotificationPeripheralBatteryInfo",
                            "values": {
                                "deviceType": {"control": "ext_bat_type"},
                                "deviceId": {"control": "ext_bat_id"},
                                "batteryPercent": {"control": "ext_bat_percent"},
                            },
                        }],
                    ),
                    ctrl(
                        "send_ext_bat1", "button", "上位机 72% (type=1)",
                        role="preset", keywords=kw_ext,
                        action=[{
                            "op": "notify",
                            "struct": "UiNotificationPeripheralBatteryInfo",
                            "values": {"deviceType": 1, "deviceId": 0, "batteryPercent": 72},
                        }],
                    ),
                    ctrl(
                        "send_ext_bat2", "button", "后备电源 90% (type=2)",
                        role="preset", keywords=kw_ext,
                        action=[{
                            "op": "notify",
                            "struct": "UiNotificationPeripheralBatteryInfo",
                            "values": {"deviceType": 2, "deviceId": 0, "batteryPercent": 90},
                        }],
                    ),
                    ctrl(
                        "send_ext_bat1_low", "button", "上位机低电 8% (type=1)",
                        role="preset", keywords=kw_ext,
                        action=[{
                            "op": "notify",
                            "struct": "UiNotificationPeripheralBatteryInfo",
                            "values": {"deviceType": 1, "deviceId": 0, "batteryPercent": 8},
                        }],
                    ),
                    ctrl(
                        "send_ext_bat2_low", "button", "后备电源低电 8% (type=2)",
                        role="preset", keywords=kw_ext,
                        action=[{
                            "op": "notify",
                            "struct": "UiNotificationPeripheralBatteryInfo",
                            "values": {"deviceType": 2, "deviceId": 0, "batteryPercent": 8},
                        }],
                    ),
                ],
            })

        # Card 3: 电量显示模式 (仅 BS7535 或显式声明 supports_battery_display_mode 的产品挂载)
        defaults_sec = self.manifest.get("defaults") or {}
        if self.twin.manifest_id == "bs7535" or bool(defaults_sec.get("supports_battery_display_mode", False)):
            kw_disp = kw + " 显示模式 百分比 图标 batteryLevel"
            groups.append({
                "id": "grp_battery_display_mode",
                "label": "电量显示模式 · 通用配置",
                "description": "通过 GET_USER_COMMON_CONFIG 回包控制主状态栏电池以「仅图标」或「百分比」显示（仅 BS7535 消费）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_disp,
                "controls": [
                    ctrl(
                        "battery_display_mode", "select", "显示方式", default=bat_mode_def,
                        options=[{"value": 0, "label": "0: 仅图标"}, {"value": 1, "label": "1: 百分比"}],
                        keywords=kw_disp,
                    ),
                    ctrl(
                        "apply_battery_display_mode", "button", "应用电量显示模式",
                        role="primary", keywords=kw_disp,
                        action=[{
                            "op": "response",
                            "msg": "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
                            "struct": "UiResponseGetUserCommonConfig",
                            "values": {
                                "showDateTime": (
                                    {"control": "show_datetime"}
                                    if ("osd_video" in self.twin.plugins and (
                                        not cov_notifs or "MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH" in cov_notifs
                                        or self.twin.manifest_id in ("bs7535", "zk1756")
                                    ))
                                    else int(self.twin.state.get("show_datetime", 1))
                                ),
                                "standbyTimeout": 300,
                                "shutdownTimeout": 0,
                                "distanceUnit": 0,
                                "batteryLevel": {"control": "battery_display_mode"},
                            },
                        }],
                    ),
                ],
            })

        return groups
