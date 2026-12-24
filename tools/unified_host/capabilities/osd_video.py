"""OSD, video display, zoom, freeze, pseudo-color, camera & IR image capability."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class OsdVideoCapability(CapabilityPlugin):
    cap_id = "osd_video"
    title = "OSD 与视频图像"
    tab_id = "tab_power_osd"
    tab_label = "电源/显示"
    keywords = "OSD 日期 时间 变倍 zoom 伪彩 观察模式 融合 冻结 昼夜 目标识别 曝光 增益 7.2.10"
    handled_requests = (
        "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING",
        "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING",
        "MSG_4_REQ_RES_PIP_SWITCH",
        "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH",
        "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST",
        "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST",
        "MSG_4_REQ_RES_VIDEO_ZOOM",
        "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE",
        "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH",
        "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA",
        "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING",
        "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST",
        "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST",
        "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST",
        "MSG_4_REQ_RES_CAMERA_HUE_ADJUST",
        "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH",
        "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST",
        "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST",
        "MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO",
        "MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST",
        "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA",
        "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING",
        "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST",
        "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST",
        "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST",
        "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING",
        "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        for k, v in (
            ("zoom_value", 1.0), ("zoom_precision", 1), ("main_mode", 2), ("pip_mode", 1),
            ("observe_mode", 0), ("pip_sw", 0), ("extend_sw", 0), ("ext_disp_sw", 0),
            ("freeze_sw", 0), ("recog_sw", 0), ("recognition", 0), ("main_bri", 75),
            ("main_con", 50), ("disp_brightness", 50), ("disp_contrast", 50),
            ("cam_mode", 0), ("day_night", 0), ("cam_bri", 50), ("vis_brightness", 50),
            ("cam_con", 50), ("vis_contrast", 50), ("cam_sat", 50), ("cam_hue", 50),
            ("fog_sw", 0), ("vis_fog_sw", 0), ("fog_str", 40), ("vis_fog_strength", 40),
            ("vis_enhance_type", 1), ("vis_enhance_strength", 50),
            ("ae_auto", 1), ("exposure_time_type", 1),
            ("isp_dgain_type", 1), ("sensor_dgain_type", 1), ("sensor_again_type", 1),
            ("isp_dgain", 20), ("sensor_dgain", 20), ("sensor_again", 20),
            ("exposure_us", 10000), ("min_exposure_us", 100),
            ("max_exposure_us", 33000),
            ("exp_info_min_us", None), ("exp_info_max_us", None),
            ("pseudo_color", 0),
            ("pseudo_color_count", defaults.get("pseudo_color_count", 8)),
            ("observe_scene_count", defaults.get("observe_scene_count", 4)),
            ("ir_brightness", 50), ("ir_contrast", 50), ("ir_enhance", 5),
            ("ir_scenario", 0), ("ir_hotspot", 0), ("brightness", 5), ("contrast", 5),
            ("sharpness", 5),
        ):
            state.setdefault(k, v)

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        defaults = self.manifest.get("defaults", {})
        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            d = int(fields.get("direction", 1))
            step = float(defaults.get("zoom_step", 1.0))
            zmax = float(defaults.get("zoom_max", 8.0))
            cur = float(st["zoom_value"])
            nxt = min(zmax, round(cur + step, 1)) if d == 1 else max(1.0, round(cur - step, 1))
            st["zoom_value"] = nxt
            return "数字变倍 -> %.1fX" % nxt
        if msg_name == "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING":
            val = int(fields.get("mainObserveMode", 2))
            st["main_mode"] = val
            st["observe_mode"] = val
            return "主画面模式=%s" % val
        if msg_name == "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING":
            st["pip_mode"] = int(fields.get("pipObserveMode", 0))
            return "PIP源=%s" % st["pip_mode"]
        if msg_name == "MSG_4_REQ_RES_PIP_SWITCH":
            st["pip_sw"] = int(fields.get("sw", 0))
            return "PIP=%s" % st["pip_sw"]
        if msg_name == "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH":
            st["extend_sw"] = int(fields.get("sw", 0))
            st["ext_disp_sw"] = st["extend_sw"]
            return "扩展显示=%s" % st["extend_sw"]
        if msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            st["freeze_sw"] = int(fields.get("freeze", 0))
            return "画面冻结=%s" % st["freeze_sw"]
        if msg_name == "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH":
            st["recog_sw"] = int(fields.get("sw", 0))
            st["recognition"] = st["recog_sw"]
            return "目标识别=%s" % st["recog_sw"]
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST":
            st["main_bri"] = int(fields.get("brightness", 50))
            st["disp_brightness"] = st["main_bri"]
            return "主显亮度=%s" % st["main_bri"]
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST":
            st["main_con"] = int(fields.get("contrast", 50))
            st["disp_contrast"] = st["main_con"]
            return "主显对比度=%s" % st["main_con"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING":
            st["cam_mode"] = int(fields.get("mode", 0))
            st["day_night"] = st["cam_mode"]
            return "昼夜模式=%s" % st["cam_mode"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST":
            st["cam_bri"] = int(fields.get("brightness", 50))
            st["vis_brightness"] = st["cam_bri"]
            return "可见光亮度=%s" % st["cam_bri"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST":
            st["cam_con"] = int(fields.get("contrast", 50))
            st["vis_contrast"] = st["cam_con"]
            return "可见光对比度=%s" % st["cam_con"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST":
            st["cam_sat"] = int(fields.get("saturation", 50))
            return "可见光饱和度=%s" % st["cam_sat"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_HUE_ADJUST":
            st["cam_hue"] = int(fields.get("hue", 50))
            return "可见光色调=%s" % st["cam_hue"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH":
            st["fog_sw"] = int(fields.get("sw", 0))
            st["vis_fog_sw"] = st["fog_sw"]
            return "透雾开关=%s" % st["fog_sw"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST":
            st["fog_str"] = int(fields.get("intensity", 50))
            st["vis_fog_strength"] = st["fog_str"]
            return "透雾强度=%s" % st["fog_str"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST":
            st["vis_enhance_type"] = int(fields.get("enhanceType", 1))
            if st["vis_enhance_type"] == 0:
                st["vis_enhance_strength"] = int(fields.get("strength", st["vis_enhance_strength"]))
            return "可见光图像增强 type=%d str=%d" % (st["vis_enhance_type"], st["vis_enhance_strength"])
        if msg_name == "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST":
            exp_t = int(fields.get("exposureType", fields.get("autoExposure", 1)))
            st["ae_auto"] = exp_t
            if exp_t == 1:
                st["exposure_time_type"] = 1
                st["isp_dgain_type"] = 1
                st["sensor_dgain_type"] = 1
                st["sensor_again_type"] = 1
            else:
                exp_us = int(fields.get("exposureTimeUs", 0xFFFFFFFF))
                if exp_us == 0xFFFFFFFF:
                    st["exposure_time_type"] = 1
                else:
                    st["exposure_us"] = exp_us
                    st["exposure_time_type"] = 0
                for fname, state_k, type_k in (
                    ("manualIspDigitalGain", "isp_dgain", "isp_dgain_type"),
                    ("manualSensorDigitalGain", "sensor_dgain", "sensor_dgain_type"),
                    ("manualSensorAnalogGain", "sensor_again", "sensor_again_type"),
                ):
                    g_val = int(fields.get(fname, 0xFF))
                    if g_val == 0xFF:
                        st[type_k] = 1
                    elif g_val <= 100:
                        st[state_k] = g_val
                        st[type_k] = 0
            return "可见光曝光 type=%d exp=%dus" % (st["ae_auto"], st["exposure_us"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            if self.twin.result_code == 0:
                st["pseudo_color"] = int(fields.get("mode", 0))
            return "红外伪彩=%s (result=%d)" % (fields.get("mode", 0), self.twin.result_code)
        if msg_name == "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST":
            st["ir_brightness"] = int(fields.get("brightness", 50))
            st["brightness"] = st["ir_brightness"]
            return "红外亮度=%s" % st["ir_brightness"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST":
            st["ir_contrast"] = int(fields.get("contrast", 50))
            st["contrast"] = st["ir_contrast"]
            return "红外对比度=%s" % st["ir_contrast"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST":
            st["ir_enhance"] = int(fields.get("strength", fields.get("sharpness", 2)))
            st["sharpness"] = st["ir_enhance"]
            return "红外细节增强=%s" % st["ir_enhance"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING":
            st["ir_scenario"] = int(fields.get("mode", 0))
            return "红外场景模式=%s" % st["ir_scenario"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH":
            st["ir_hotspot"] = int(fields.get("sw", 0))
            return "热点追踪=%s" % st["ir_hotspot"]
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA":
            self.twin.send_response_struct(msg_name, "UiResponseGetVideoInputCameraParameters", {
                "result": res_u8,
                "minExposureTimeUs": int(st["min_exposure_us"]),
                "maxExposureTimeUs": int(st["max_exposure_us"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO":
            info_min = st["min_exposure_us"] if st.get("exp_info_min_us") is None else st["exp_info_min_us"]
            info_max = st["max_exposure_us"] if st.get("exp_info_max_us") is None else st["exp_info_max_us"]
            self.twin.send_response_struct(msg_name, "UiResponseGetCameraExposureInfo", {
                "result": res_u8,
                "exposureType": int(st["ae_auto"]),
                "exposureTimeType": int(st["exposure_time_type"]),
                "ispDigitalGainType": int(st["isp_dgain_type"]),
                "sensorDigitalGainType": int(st["sensor_dgain_type"]),
                "sensorAnalogGainType": int(st["sensor_again_type"]),
                "minExposureTimeUs": int(info_min),
                "maxExposureTimeUs": int(info_max),
                "exposureTimeUs": int(st["exposure_us"]),
                "ispDigitalGain": int(st["isp_dgain"]),
                "sensorDigitalGain": int(st["sensor_dgain"]),
                "sensorAnalogGain": int(st["sensor_again"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA":
            self.twin.send_response_struct(msg_name, "UiResponseGetVideoInputInfraredParameters", {
                "result": res_u8,
                "pseudoColorCount": int(st["pseudo_color_count"]),
                "observeSceneCount": int(st["observe_scene_count"]),
            })
            return True
        return False

    def closed_loop_notify(self, msg_name: str, fields: dict[str, Any]) -> None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            self.twin.send_notify("UiNotificationVideoZoomInfo", {
                "zoomValue": float(st["zoom_value"]),
                "precision": int(st["zoom_precision"]),
            })
        elif msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            self.twin.send_notify("UiNotificationVideoOutputFreezing", {"state": int(st["freeze_sw"])})
        elif msg_name in ("MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING", "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING"):
            self.twin.send_notify("UiNotificationObserveMode", {
                "mainScreenMode": int(st["main_mode"]),
                "pipMode": int(st.get("pip_mode", st.get("pip_sw", 0))),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            self.twin.send_notify("UiNotificationInfraredPseudoColorMode", {"mode": int(st["pseudo_color"])})

    def ui_groups(self) -> list[dict[str, Any]]:
        defaults_sec = self.manifest.get("defaults", {})
        st = defaults_sec.get("state", {})
        z_def = float(st.get("zoom_value", 1.0))
        pc_cnt = int(defaults_sec.get("pseudo_color_count", 15) or 15)
        cov_notifs = set((self.manifest.get("coverage") or {}).get("notifications") or ())
        cov_reqs = set((self.manifest.get("coverage") or {}).get("requests") or ())
        kw = self.keywords
        groups: list[dict[str, Any]] = []

        if not cov_notifs or "MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH" in cov_notifs or self.twin.manifest_id in ("bs7535", "zk1756"):
            kw_osd = kw + " 日期 时间 osd show_datetime"
            groups.append({
                "id": "grp_osd_switch",
                "label": "OSD 叠加显示开关 (OsdShowSwitch)",
                "description": "下发 MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH：控制状态栏日期时间与 OSD 整体显隐（-1 表示保持不变）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_osd,
                "controls": [
                    ctrl("show_datetime", "select", "日期时间显示", default=int(st.get("show_datetime", 1)),
                         options=[{"value": 1, "label": "1: 显示"}, {"value": 0, "label": "0: 隐藏"}, {"value": -1, "label": "-1: 不变"}],
                         keywords=kw_osd),
                    ctrl("send_osd_switch", "button", "按上方参数下发 OSD 开关", role="primary", keywords=kw_osd,
                         action=[{"op": "notify", "struct": "UiNotificationOsdShowSwitch",
                                  "values": {"all": 1, "datetime": {"control": "show_datetime"}}}]),
                    ctrl("osd_hide_all", "button", "隐藏全部 OSD (all=0)", role="preset", keywords=kw_osd,
                         action=[{"op": "notify", "struct": "UiNotificationOsdShowSwitch",
                                  "values": {"all": 0, "datetime": -1}}]),
                    ctrl("osd_show_all", "button", "恢复显示全部 OSD (all=1)", role="preset", keywords=kw_osd,
                         action=[{"op": "notify", "struct": "UiNotificationOsdShowSwitch",
                                  "values": {"all": 1, "datetime": 1}}]),
                ],
            })

        kw_zoom = kw + " 变倍 zoom"
        groups.append({
            "id": "grp_video_zoom",
            "label": "视频数字变倍 (VideoZoomInfo)",
            "description": "下发 MSG_4_NOTIFY_VIDEO_ZOOM_INFO：同步画面倍率文本与保留小数位",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw_zoom,
            "controls": [
                ctrl("zoom", "entry", "变倍倍率 (1.0~16.0)", default=z_def, min=1.0, max=16.0, keywords=kw_zoom),
                ctrl("zoom_precision", "spin", "小数位数 (0~2)", default=int(st.get("zoom_precision", 1)),
                     min=0, max=2, step=1, keywords=kw_zoom),
                ctrl("send_zoom", "button", "按上方参数下发变倍通知", role="primary", keywords=kw_zoom,
                     action=[{"op": "notify", "struct": "UiNotificationVideoZoomInfo",
                              "values": {"zoomValue": {"control": "zoom"}, "precision": {"control": "zoom_precision"}}}]),
                ctrl("zoom_1x", "button", "1.0x", role="preset", keywords=kw_zoom,
                     action=[{"op": "notify", "struct": "UiNotificationVideoZoomInfo", "values": {"zoomValue": 1.0, "precision": 1}}]),
                ctrl("zoom_2x", "button", "2.0x", role="preset", keywords=kw_zoom,
                     action=[{"op": "notify", "struct": "UiNotificationVideoZoomInfo", "values": {"zoomValue": 2.0, "precision": 1}}]),
                ctrl("zoom_4x", "button", "4.0x", role="preset", keywords=kw_zoom,
                     action=[{"op": "notify", "struct": "UiNotificationVideoZoomInfo", "values": {"zoomValue": 4.0, "precision": 1}}]),
                ctrl("zoom_8x", "button", "8.0x", role="preset", keywords=kw_zoom,
                     action=[{"op": "notify", "struct": "UiNotificationVideoZoomInfo", "values": {"zoomValue": 8.0, "precision": 1}}]),
            ],
        })

        if not cov_notifs or "MSG_4_NOTIFY_OBSERVE_MODE" in cov_notifs or self.twin.manifest_id in ("bs7535", "rg26c"):
            kw_obs = kw + " 观察模式 白光 红外 融合"
            groups.append({
                "id": "grp_observe_mode",
                "label": "主画面观察模式 (ObserveMode)",
                "description": "下发 MSG_4_NOTIFY_OBSERVE_MODE：切换主画面视频通道（白光 / 红外 / 融合）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_obs,
                "controls": [
                    ctrl("observe_mode", "select", "主画面通道", default=int(st.get("main_mode", 2)),
                         options=[{"value": 0, "label": "0: 白光"}, {"value": 1, "label": "1: 红外"}, {"value": 2, "label": "2: 融合"}],
                         keywords=kw_obs),
                    ctrl("send_observe_mode", "button", "按上方参数下发观察模式", role="primary", keywords=kw_obs,
                         action=[{"op": "notify", "struct": "UiNotificationObserveMode",
                                  "values": {"mainScreenMode": {"control": "observe_mode"}, "pipMode": 0}}]),
                ],
            })

        if not cov_notifs or "MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE" in cov_notifs or self.twin.manifest_id in ("bs7535", "zk1756"):
            kw_pc = kw + " 伪彩 极性 红外"
            max_pc = max(0, min(14, pc_cnt - 1))
            groups.append({
                "id": "grp_pseudo_color",
                "label": "红外伪彩模式 (InfraredPseudoColorMode)",
                "description": "下发 MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE：同步当前红外伪彩极性索引",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_pc,
                "controls": [
                    ctrl("pseudo_color", "spin", "红外伪彩索引 (0~%d)" % max_pc,
                         default=int(st.get("pseudo_color", 0)), min=0, max=max_pc, step=1, keywords=kw_pc),
                    ctrl("send_pseudo_color", "button", "按上方参数下发伪彩模式", role="primary", keywords=kw_pc,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredPseudoColorMode",
                                  "values": {"mode": {"control": "pseudo_color"}}}]),
                    ctrl("pseudo_white_hot", "button", "白热 (0)", role="preset", keywords=kw_pc,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredPseudoColorMode", "values": {"mode": 0}}]),
                    ctrl("pseudo_black_hot", "button", "黑热 (1)", role="preset", keywords=kw_pc,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredPseudoColorMode", "values": {"mode": 1}}]),
                    ctrl("pseudo_iron", "button", "铁红 (2)", role="preset", keywords=kw_pc,
                         action=[{"op": "notify", "struct": "UiNotificationInfraredPseudoColorMode", "values": {"mode": 2}}]),
                ],
            })

        if "MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO" in cov_reqs or self.twin.manifest_id == "bs7535":
            kw_exp = kw + " 曝光 增益 曝光时间 AE 步进 7.2.10 0x03040109 exposure gain min max"
            groups.append({
                "id": "grp_camera_exposure",
                "label": "7.2.10 可见光曝光参数与上下限 (0x03040109)",
                "description": "更新孪生体曝光与 4 项独立自动开关，并立即回传 7.2.10（min/max 填 0 表示无效、保持原限值；进菜单仅请求 7.2.10，步进 1/5/50ms）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_exp,
                "controls": [
                    ctrl(
                        "cam_ae_auto", "select", "总曝光模式", default=int(st.get("ae_auto", 1)),
                        options=[{"value": 0, "label": "0: 手动"}, {"value": 1, "label": "1: 自动"}],
                        keywords=kw_exp,
                    ),
                    ctrl(
                        "cam_exp_time_auto", "select", "曝光时间模式", default=int(st.get("exposure_time_type", 1)),
                        options=[{"value": 0, "label": "0: 手动"}, {"value": 1, "label": "1: 自动"}],
                        keywords=kw_exp, note="仅总模式=手动(0)时生效",
                    ),
                    ctrl(
                        "cam_isp_dgain_auto", "select", "ISP 增益模式", default=int(st.get("isp_dgain_type", 1)),
                        options=[{"value": 0, "label": "0: 手动"}, {"value": 1, "label": "1: 自动"}],
                        keywords=kw_exp,
                    ),
                    ctrl(
                        "cam_sensor_dgain_auto", "select", "Sensor 数增模式", default=int(st.get("sensor_dgain_type", 1)),
                        options=[{"value": 0, "label": "0: 手动"}, {"value": 1, "label": "1: 自动"}],
                        keywords=kw_exp,
                    ),
                    ctrl(
                        "cam_sensor_again_auto", "select", "Sensor 模增模式", default=int(st.get("sensor_again_type", 1)),
                        options=[{"value": 0, "label": "0: 手动"}, {"value": 1, "label": "1: 自动"}],
                        keywords=kw_exp,
                    ),
                    ctrl(
                        "cam_exposure_us", "entry", "当前曝光 (us)",
                        default=int(st.get("exposure_us", 10000)), min=0, max=10000000,
                        keywords=kw_exp, note="微秒；手动下 UI 显示整数 ms (exposure_us / 1000)",
                    ),
                    ctrl(
                        "cam_min_exposure_us", "entry", "最小曝光 (us, 0=无效)",
                        default=int(st.get("min_exposure_us", 100)), min=0, max=10000000,
                        keywords=kw_exp, note="7.2.10 minExposureTimeUs；0 表示无效、保持原最小限值",
                    ),
                    ctrl(
                        "cam_max_exposure_us", "entry", "最大曝光 (us, 0=无效)",
                        default=int(st.get("max_exposure_us", 33000)), min=0, max=10000000,
                        keywords=kw_exp, note="7.2.10 maxExposureTimeUs；0 表示无效、保持原最大限值",
                    ),
                    ctrl(
                        "cam_isp_dgain", "spin", "ISP 数字增益 (0~100)",
                        default=int(st.get("isp_dgain", 20)), min=0, max=100, step=1,
                        keywords=kw_exp, note="协议 0~100，UI 1:1 步进 1",
                    ),
                    ctrl(
                        "cam_sensor_dgain", "spin", "Sensor 数字增益 (0~100)",
                        default=int(st.get("sensor_dgain", 20)), min=0, max=100, step=1,
                        keywords=kw_exp, note="协议 0~100，UI 1:1 步进 1",
                    ),
                    ctrl(
                        "cam_sensor_again", "spin", "Sensor 模拟增益 (0~100)",
                        default=int(st.get("sensor_again", 20)), min=0, max=100, step=1,
                        keywords=kw_exp, note="协议 0~100，UI 1:1 步进 1",
                    ),
                    ctrl(
                        "apply_camera_exposure", "button", "按上方参数应用并同步 7.2.10",
                        role="primary", keywords=kw_exp,
                        action=[{
                            "op": "model",
                            "method": "apply_camera_exposure",
                            "kwargs": {
                                "ae_auto": {"control": "cam_ae_auto"},
                                "exposure_time_type": {"control": "cam_exp_time_auto"},
                                "isp_dgain_type": {"control": "cam_isp_dgain_auto"},
                                "sensor_dgain_type": {"control": "cam_sensor_dgain_auto"},
                                "sensor_again_type": {"control": "cam_sensor_again_auto"},
                                "exposure_us": {"control": "cam_exposure_us"},
                                "min_exposure_us": {"control": "cam_min_exposure_us"},
                                "max_exposure_us": {"control": "cam_max_exposure_us"},
                                "isp_dgain": {"control": "cam_isp_dgain"},
                                "sensor_dgain": {"control": "cam_sensor_dgain"},
                                "sensor_again": {"control": "cam_sensor_again"},
                            },
                        }],
                    ),
                    ctrl(
                        "preset_exp_segmented", "button", "全手动分段 · 7ms (2~250ms · 1/5/50ms)",
                        role="preset", keywords=kw_exp,
                        action=[{
                            "op": "model",
                            "method": "apply_camera_exposure",
                            "kwargs": {
                                "ae_auto": 0, "exposure_time_type": 0,
                                "isp_dgain_type": 0, "sensor_dgain_type": 0, "sensor_again_type": 0,
                                "exposure_us": 7000,
                                "min_exposure_us": 2000, "max_exposure_us": 250000,
                                "isp_dgain": 40, "sensor_dgain": 60, "sensor_again": 80,
                            },
                        }],
                    ),
                    ctrl(
                        "preset_exp_mix_time_only", "button", "混合手动 · 仅曝光时间 15ms (3增益自动)",
                        role="preset", keywords=kw_exp,
                        action=[{
                            "op": "model",
                            "method": "apply_camera_exposure",
                            "kwargs": {
                                "ae_auto": 0, "exposure_time_type": 0,
                                "isp_dgain_type": 1, "sensor_dgain_type": 1, "sensor_again_type": 1,
                                "exposure_us": 15000,
                                "min_exposure_us": 2000, "max_exposure_us": 250000,
                                "isp_dgain": 40, "sensor_dgain": 60, "sensor_again": 80,
                            },
                        }],
                    ),
                    ctrl(
                        "preset_exp_zero_invalid", "button", "7.2.10 限值无效 · min=0 max=0 (保原限值)",
                        role="preset", keywords=kw_exp,
                        action=[{
                            "op": "model",
                            "method": "apply_camera_exposure",
                            "kwargs": {
                                "ae_auto": 0, "exposure_time_type": 0,
                                "isp_dgain_type": 0, "sensor_dgain_type": 0, "sensor_again_type": 0,
                                "exposure_us": 15000,
                                "min_exposure_us": 0, "max_exposure_us": 0,
                                "isp_dgain": 30, "sensor_dgain": 50, "sensor_again": 70,
                            },
                        }],
                    ),
                    ctrl(
                        "preset_exp_subms", "button", "总自动 · 2ms (0.1~33ms · 增益20/20/20)",
                        role="preset", keywords=kw_exp,
                        action=[{
                            "op": "model",
                            "method": "apply_camera_exposure",
                            "kwargs": {
                                "ae_auto": 1, "exposure_time_type": 1,
                                "isp_dgain_type": 1, "sensor_dgain_type": 1, "sensor_again_type": 1,
                                "exposure_us": 2000,
                                "min_exposure_us": 100, "max_exposure_us": 33000,
                                "isp_dgain": 20, "sensor_dgain": 20, "sensor_again": 20,
                            },
                        }],
                    ),
                ],
            })

        return groups
