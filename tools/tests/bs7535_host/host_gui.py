#!/usr/bin/env python3
"""BS7535 独立可视化 9341 主控模拟器 + 实景/空间位置校验台。

用法：
  python tools/tests/bs7535_host/host_gui.py               # 打开主控模拟器窗口
  python tools/tests/bs7535_host/host_gui.py --auto-start  # 启动即拉起 BS7535 模拟器并连接
  python tools/tests/bs7535_host/host_gui.py --selftest    # 离线自检（用于回归验证）
"""

import argparse
import datetime
import importlib.util
import json
import os
import queue
import sys
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

HERE = os.path.dirname(os.path.abspath(__file__))
_RG26C_HOST = os.path.abspath(os.path.join(HERE, "..", "rg26c_host"))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
if _RG26C_HOST not in sys.path:
    sys.path.append(_RG26C_HOST)

import geo          # noqa: E402
import host_model   # noqa: E402
import link         # noqa: E402
import simproc      # noqa: E402

UICODE_ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
DEFAULT_EXE = os.path.join(
    UICODE_ROOT, "cmake-build", "sim", "bs7535", "Release", "bin",
    "bs7535UiAarch64V01c01Glibc.exe",
)

CANVAS_W = 1280
CANVAS_H = 1024
# SIM_FRAME_BUF_BYTES 上限为 3 MB，1280x1024x3=3.93MB 会超限；限制实景抓帧在 <=960x768 (5:4 = 2.21MB)
MAX_PREVIEW_W = 960
MAX_PREVIEW_H = 768


class BsHostSimulatorApp(object):
    def __init__(self, root, exe_path=DEFAULT_EXE, auto_start=False, port=29342):
        self.root = root
        self.exe_path = exe_path
        self.default_port = int(port)
        self.root.title("BS7535 9341 主控模拟器 & 界面几何校验台 (1280x1024)")
        self.root.geometry("1520x940")

        self.sim = None
        self.model = host_model.BsHostControllerModel(log_cb=self._on_model_log, stdout_log=True)
        self._log_queue = queue.Queue()
        self._log_entries = []
        self._last_dump = None
        self._last_audit = None
        self._last_state = None
        self._canvas_items = {}
        self._hit_boxes = []
        self._node_by_path = {}
        self._selected_path = None
        self._selecting = False
        self._refreshing = False
        self._frame_fetching = False
        self._screen_photo = None
        self._last_frame_ppm = None
        self._last_frame_dims = (0, 0)
        self._refresh_job = None
        self._redraw_job = None
        self._record_timer_sec = 0
        self._auto_suite_running = False
        self._auto_suite_done = False

        self._build_ui()
        self._refresh_coverage_banner()

        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self.root.after(40, self._poll_loop)
        self.root.after(300, self._sim_tick)
        self.root.after(600, self._screen_tick)
        self.root.after(1000, self._record_tick)
        if auto_start:
            self.root.after(150, self.start_and_connect_sim)

    # ------------------------------------------------------------------
    # UI 构建
    # ------------------------------------------------------------------
    def _build_ui(self):
        top = ttk.Frame(self.root, padding=6)
        top.pack(fill=tk.X)

        ttk.Label(top, text="语言:").pack(side=tk.LEFT)
        self.var_lang = tk.StringVar(value="0:中文")
        ttk.Combobox(
            top, textvariable=self.var_lang, width=10, state="readonly",
            values=["0:中文", "1:English", "2:Русский"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="首屏:").pack(side=tk.LEFT)
        self.var_selfpass = tk.StringVar(value="0:主观察屏")
        ttk.Combobox(
            top, textvariable=self.var_selfpass, width=14, state="readonly",
            values=["0:主观察屏", "1:6项自检屏(-p 1)"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="端口:").pack(side=tk.LEFT)
        self.var_port = tk.StringVar(value=str(self.default_port))
        ttk.Entry(top, textvariable=self.var_port, width=6).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Button(top, text="启动并连接 UI", command=self.start_and_connect_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="连接已有端口", command=self.connect_existing_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="停止模拟器", command=self.stop_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="抓几何&状态", command=self.refresh_inspection).pack(side=tk.LEFT, padx=4)
        ttk.Button(top, text="一键全自动遍历测试", command=self.run_auto_walkthrough).pack(side=tk.LEFT, padx=4)

        bar2 = ttk.Frame(self.root, padding=(6, 0, 6, 4))
        bar2.pack(fill=tk.X)
        self.var_auto_reply = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="自动回复UI请求", variable=self.var_auto_reply,
                        command=self._sync_policy).pack(side=tk.LEFT, padx=(0, 8))
        self.var_closed_loop = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="闭环物理联动", variable=self.var_closed_loop,
                        command=self._sync_policy).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Label(bar2, text="应答Result:").pack(side=tk.LEFT)
        self.var_result = tk.StringVar(value="0:成功")
        cb_res = ttk.Combobox(
            bar2, textvariable=self.var_result, width=9, state="readonly",
            values=["0:成功", "1:失败"],
        )
        cb_res.pack(side=tk.LEFT, padx=(2, 8))
        cb_res.bind("<<ComboboxSelected>>", lambda _e: self._sync_policy())
        self.var_auto_geo = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="操作后自动刷画面/几何", variable=self.var_auto_geo).pack(side=tk.LEFT, padx=(0, 8))
        self.var_live_sim = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar2, text="动态姿态模拟", variable=self.var_live_sim,
                        command=self._sync_policy).pack(side=tk.LEFT, padx=(0, 8))
        self.var_status = tk.StringVar(value="未连接")
        ttk.Label(bar2, textvariable=self.var_status, foreground="#0066CC",
                  font=("Microsoft YaHei UI", 9, "bold")).pack(side=tk.RIGHT)

        # BS7535 直观垂直 4 键遥控条: keyCode 0(+)=UP, keyCode 1(-)=DOWN, keyCode 4(M)=ENTER, ESC
        self.var_in_menu = tk.IntVar(value=1)
        bar_remote = ttk.Frame(self.root, padding=(6, 0, 6, 4))
        bar_remote.pack(fill=tk.X)
        ttk.Label(bar_remote, text="遥控按键:").pack(side=tk.LEFT, padx=(0, 4))
        ttk.Button(bar_remote, text="开菜单", width=7,
                   command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 1, "option": 0})).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="ESC 退回", width=8,
                   command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 0})).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="关全部菜单", width=10,
                   command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 1})).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="▲ UP (+/上移/+1)", width=15, command=lambda: self._send_key(0)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="▼ DOWN (-/下移/-1)", width=16, command=lambda: self._send_key(1)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="⏎ ENTER (M)", width=12, command=lambda: self._send_key(4)).pack(side=tk.LEFT, padx=2)
        ttk.Checkbutton(bar_remote, text="inMenu=1", variable=self.var_in_menu).pack(side=tk.LEFT, padx=(6, 4))

        self.root.bind("<Up>", lambda e: self._on_remote_hotkey("up"))
        self.root.bind("<Down>", lambda e: self._on_remote_hotkey("down"))
        self.root.bind("<Return>", lambda e: self._on_remote_hotkey("enter"))
        self.root.bind("<Escape>", lambda e: self._on_remote_hotkey("esc"))

        v_pane = ttk.PanedWindow(self.root, orient=tk.VERTICAL)
        v_pane.pack(fill=tk.BOTH, expand=True, padx=6, pady=2)
        h_pane = ttk.PanedWindow(v_pane, orient=tk.HORIZONTAL)
        v_pane.add(h_pane, weight=3)

        left_frame = ttk.Frame(h_pane, width=480)
        h_pane.add(left_frame, weight=2)
        self.nb_ctrl = ttk.Notebook(left_frame)
        self.nb_ctrl.pack(fill=tk.BOTH, expand=True)
        self._build_ctrl_tab_sys()
        self._build_ctrl_tab_hud()
        self._build_ctrl_tab_sensors()
        self._build_ctrl_tab_reticle()
        self._build_ctrl_tab_media_cov()

        right_frame = ttk.Frame(h_pane)
        h_pane.add(right_frame, weight=4)
        self.nb_geo = ttk.Notebook(right_frame)
        self.nb_geo.pack(fill=tk.BOTH, expand=True)
        self._build_geo_canvas_tab()
        self._build_geo_audit_tab()
        self._build_geo_tree_tab()

        bottom = ttk.Frame(v_pane, height=230)
        v_pane.add(bottom, weight=1)
        self._build_log_panel(bottom)

    # ---- Tab 1: 系统 / 能力 / OSD / 无线 / 自检 / 弹窗 ----
    def _build_ctrl_tab_sys(self):
        tab = ttk.Frame(self.nb_ctrl, padding=5)
        self.nb_ctrl.add(tab, text="系统/能力/自检")

        lf_lang = ttk.LabelFrame(tab, text="初始配置 (DeviceInitConfig 热切换语言与 AI 开关)", padding=4)
        lf_lang.pack(fill=tk.X, pady=2)
        rl = ttk.Frame(lf_lang)
        rl.pack(fill=tk.X)
        ttk.Button(rl, text="中文(0)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rl, text="English(1)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rl, text="Русский(2)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 2})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf_ab = ttk.LabelFrame(tab, text="设备外设能力 (DeviceAbility L1 菜单动态裁剪)", padding=4)
        lf_ab.pack(fill=tk.X, pady=2)
        self.ab_vars = {}
        ab_items = [
            ("cameraVideoInputCount", "可见光", 1),
            ("infraredVideoInputCount", "红外", 1),
            ("mcfVideoInputCount", "双光融合", 1),
            ("mainDisplayCount", "主显示", 1),
            ("extendedDisplayCount", "扩展CVBS", 1),
            ("wifiCount", "WiFi", 1),
            ("bleCount", "蓝牙", 1),
            ("sleCount", "星闪SLE", 1),
            ("compassCount", "电子罗盘", 1),
            ("rangeFinderCount", "测距机", 1),
        ]
        gf = ttk.Frame(lf_ab)
        gf.pack(fill=tk.X)
        for idx, (field, label, default) in enumerate(ab_items):
            v = tk.IntVar(value=default)
            self.ab_vars[field] = v
            ttk.Checkbutton(gf, text=label, variable=v).grid(row=idx // 5, column=idx % 5, sticky=tk.W, padx=2)
        rab = ttk.Frame(lf_ab)
        rab.pack(fill=tk.X, pady=(3, 0))
        ttk.Button(rab, text="下发能力配置", command=self._send_ability).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rab, text="全开(10项)", command=lambda: self._preset_ability(True)).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rab, text="裁减测距+罗盘(8项)", command=lambda: self._preset_ability(False)).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf_ds = ttk.LabelFrame(tab, text="OSD 显隐 & 无线连接状态 (支持 ROE_S8 = -1 不变哨兵)", padding=4)
        lf_ds.pack(fill=tk.X, pady=2)
        ro = ttk.Frame(lf_ds)
        ro.pack(fill=tk.X)
        self.var_osd_all = tk.IntVar(value=1)
        self.var_osd_dt = tk.IntVar(value=1)
        ttk.Label(ro, text="OSD总(-1/0/1):").pack(side=tk.LEFT)
        ttk.Spinbox(ro, from_=-1, to=1, textvariable=self.var_osd_all, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Label(ro, text="日期时间:").pack(side=tk.LEFT)
        ttk.Spinbox(ro, from_=-1, to=1, textvariable=self.var_osd_dt, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Button(ro, text="发OSD开关", command=lambda: self._send("UiNotificationOsdShowSwitch", {
            "all": int(self.var_osd_all.get()), "datetime": int(self.var_osd_dt.get()),
        })).pack(side=tk.LEFT, padx=4)
        ttk.Button(ro, text="全显", command=lambda: self._send("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})).pack(side=tk.LEFT, padx=2)
        ttk.Button(ro, text="纯观(OSD关)", command=lambda: self._send("UiNotificationOsdShowSwitch", {"all": 0, "datetime": -1})).pack(side=tk.LEFT, padx=2)

        rw = ttk.Frame(lf_ds)
        rw.pack(fill=tk.X, pady=(3, 0))
        self.var_ds_wifi = tk.IntVar(value=1)
        self.var_ds_bt = tk.IntVar(value=0)
        self.var_ds_sle = tk.IntVar(value=0)
        for lbl, var in [("WiFi:", self.var_ds_wifi), ("蓝牙:", self.var_ds_bt), ("星闪:", self.var_ds_sle)]:
            ttk.Label(rw, text=lbl).pack(side=tk.LEFT)
            ttk.Spinbox(rw, from_=-1, to=1, textvariable=var, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Button(rw, text="发DeviceStatus", command=lambda: self._send("UiNotificationDeviceStatus", {
            "wifi": int(self.var_ds_wifi.get()),
            "bluetooth": int(self.var_ds_bt.get()),
            "sle": int(self.var_ds_sle.get()),
        })).pack(side=tk.RIGHT)

        lf_st = ttk.LabelFrame(tab, text="6 项外设自检 (PeripheralSelfTestInfo [0..5])", padding=4)
        lf_st.pack(fill=tk.X, pady=2)
        self.st_vars = []
        st_names = ["可见光", "红外", "SD卡", "WiFi", "测距", "罗盘"]
        sf = ttk.Frame(lf_st)
        sf.pack(fill=tk.X)
        for i, nm in enumerate(st_names):
            ttk.Label(sf, text=nm).grid(row=i // 3, column=(i % 3) * 2, sticky=tk.W, padx=2)
            v = tk.IntVar(value=1)
            self.st_vars.append(v)
            ttk.Spinbox(sf, from_=0, to=2, textvariable=v, width=3).grid(row=i // 3, column=(i % 3) * 2 + 1, padx=3)

        sb = ttk.Frame(lf_st)
        sb.pack(fill=tk.X, pady=(3, 0))
        self.var_st_state = tk.IntVar(value=1)
        ttk.Label(sb, text="总态:").pack(side=tk.LEFT)
        ttk.Spinbox(sb, from_=0, to=1, textvariable=self.var_st_state, width=3).pack(side=tk.LEFT, padx=(2, 4))
        ttk.Button(sb, text="按面板发送", command=self._send_self_test).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(sb, text="模拟逐步自检", command=self._start_selftest_sim).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(sb, text="全正常完成", command=lambda: self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 0], "reserved": 0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(sb, text="WiFi异常", command=lambda: self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 1, "selfItem": [1, 1, 1, 2, 1, 1, 0], "reserved": 0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf_dlg = ttk.LabelFrame(tab, text="全局弹窗 (DialogBoxDisplay)", padding=4)
        lf_dlg.pack(fill=tk.X, pady=2)
        rd = ttk.Frame(lf_dlg)
        rd.pack(fill=tk.X)
        ttk.Button(rd, text="关机确认弹窗(type=2)", command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rd, text="撤销顶层(opt=0)", command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rd, text="撤销全部(opt=1)", command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    # ---- Tab 2: HUD / 观察模式 / 伪彩 / 拍摄 / 电量 ----
    def _build_ctrl_tab_hud(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="HUD/图像/拍摄")

        ttk.Button(tab, text="一键推送 A01 评审满态 HUD (融合/1000-1240m/58s/N358°/录像/满电)",
                   command=self._push_full_a01_sample).pack(fill=tk.X, pady=(0, 6))

        lf1 = ttk.LabelFrame(tab, text="观察模式 / 15 色伪彩 / 数字变倍 / 冻结", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        ttk.Label(r1, text="主(0可见/1红/2融):").pack(side=tk.LEFT)
        self.var_obs_mode = tk.IntVar(value=2)
        ttk.Spinbox(r1, from_=0, to=2, textvariable=self.var_obs_mode, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Label(r1, text="PIP:").pack(side=tk.LEFT)
        self.var_pip_mode = tk.IntVar(value=0)
        ttk.Spinbox(r1, from_=0, to=1, textvariable=self.var_pip_mode, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Button(r1, text="发ObserveMode", command=lambda: self._send("UiNotificationObserveMode", {
            "mainScreenMode": int(self.var_obs_mode.get()), "pipMode": int(self.var_pip_mode.get()),
        })).pack(side=tk.RIGHT)

        r1b = ttk.Frame(lf1)
        r1b.pack(fill=tk.X, pady=(4, 0))
        ttk.Label(r1b, text="伪彩(0..14):").pack(side=tk.LEFT)
        self.var_pseudo = tk.IntVar(value=0)
        ttk.Spinbox(r1b, from_=0, to=14, textvariable=self.var_pseudo, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Button(r1b, text="发伪彩", command=lambda: self._send("UiNotificationInfraredPseudoColorMode", {
            "mode": int(self.var_pseudo.get()),
        })).pack(side=tk.LEFT, padx=3)
        ttk.Label(r1b, text="变倍:").pack(side=tk.LEFT)
        self.var_zoom = tk.DoubleVar(value=4.0)
        ttk.Entry(r1b, textvariable=self.var_zoom, width=5).pack(side=tk.LEFT, padx=2)
        ttk.Button(r1b, text="发Zoom", command=lambda: self._send("UiNotificationVideoZoomInfo", {
            "zoomValue": float(self.var_zoom.get()), "precision": 1,
        })).pack(side=tk.LEFT, padx=2)

        r1c = ttk.Frame(lf1)
        r1c.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r1c, text="冻结开(1)", command=lambda: self._send("UiNotificationVideoOutputFreezing", {"state": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r1c, text="冻结算解(0)", command=lambda: self._send("UiNotificationVideoOutputFreezing", {"state": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="拍照指示 & 录像计时", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        r2 = ttk.Frame(lf2)
        r2.pack(fill=tk.X)
        ttk.Button(r2, text="拍照中(1)", command=lambda: self._send("UiNotificationCaptureStatus", {"action": 1})).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="拍照结束(0)", command=lambda: self._send("UiNotificationCaptureStatus", {"action": 0})).pack(side=tk.LEFT, padx=2)
        self.var_rec_sec = tk.IntVar(value=83)
        ttk.Spinbox(r2, from_=-1, to=36000, textvariable=self.var_rec_sec, width=6).pack(side=tk.LEFT, padx=4)
        ttk.Button(r2, text="发录像秒数", command=lambda: self._send("UiNotificationRecordStatus", {
            "countUpTime": int(self.var_rec_sec.get()),
        })).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="停录(-1)", command=lambda: self._send("UiNotificationRecordStatus", {
            "countUpTime": -1,
        })).pack(side=tk.LEFT, padx=2)
        self.var_rec_auto = tk.BooleanVar(value=False)
        ttk.Checkbutton(lf2, text="自动每秒递增录像计时", variable=self.var_rec_auto).pack(anchor=tk.W, pady=(3, 0))

        lf3 = ttk.LabelFrame(tab, text="SD 卡与电池电量 (PeripheralRealTimeInfo)", padding=6)
        lf3.pack(fill=tk.X, pady=3)
        r3 = ttk.Frame(lf3)
        r3.pack(fill=tk.X)
        self.var_sd_pct = tk.IntVar(value=62)
        self.var_sd_gb = tk.DoubleVar(value=30.1)
        self.var_bat_pct = tk.IntVar(value=86)
        self.var_ext_pwr = tk.IntVar(value=0)
        for lbl, var, w in [("SD%:", self.var_sd_pct, 4), ("GB:", self.var_sd_gb, 5), ("电%:", self.var_bat_pct, 4), ("外电:", self.var_ext_pwr, 3)]:
            ttk.Label(r3, text=lbl).pack(side=tk.LEFT)
            ttk.Entry(r3, textvariable=var, width=w).pack(side=tk.LEFT, padx=2)
        ttk.Button(r3, text="发RealTime", command=lambda: self._send("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": int(self.var_sd_pct.get()),
            "externalPower": int(self.var_ext_pwr.get()),
            "batteryPercent": int(self.var_bat_pct.get()),
            "sdAvailableGB": float(self.var_sd_gb.get()),
        })).pack(side=tk.RIGHT)
        r3b = ttk.Frame(lf3)
        r3b.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r3b, text="低电警报(8% 无外电)", command=lambda: self._send("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": 62, "externalPower": 0, "batteryPercent": 8, "sdAvailableGB": 30.1,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3b, text="外电恢复(86%)", command=lambda: self._send("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": 62, "externalPower": 1, "batteryPercent": 86, "sdAvailableGB": 30.1,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    # ---- Tab 3: 罗盘姿态 / 24点校准 / 测距 / 红外坏点 ----
    def _build_ctrl_tab_sensors(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="姿态/测距/坏点")

        lf1 = ttk.LabelFrame(tab, text="电子罗盘姿态 / 磁偏角 / 24 点校准", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        self.var_yaw = tk.DoubleVar(value=358.0)
        self.var_pitch = tk.DoubleVar(value=0.0)
        self.var_roll = tk.DoubleVar(value=0.0)
        self.var_live_compass = tk.BooleanVar(value=False)

        for label, var, lo, hi in [("Yaw:", self.var_yaw, 0, 359),
                                   ("Pitch:", self.var_pitch, -90, 90),
                                   ("Roll:", self.var_roll, -180, 180)]:
            rf = ttk.Frame(lf1)
            rf.pack(fill=tk.X)
            ttk.Label(rf, text=label, width=6).pack(side=tk.LEFT)
            tk.Scale(rf, from_=lo, to=hi, orient=tk.HORIZONTAL, variable=var,
                     resolution=0.5, showvalue=True, length=240,
                     command=lambda _v: self._on_compass_slide()).pack(side=tk.LEFT, fill=tk.X, expand=True)

        rc = ttk.Frame(lf1)
        rc.pack(fill=tk.X, pady=(2, 0))
        ttk.Checkbutton(rc, text="拖动实时下发", variable=self.var_live_compass).pack(side=tk.LEFT)
        ttk.Button(rc, text="发送姿态", command=self._send_compass).pack(side=tk.LEFT, padx=4)
        self.var_decl = tk.DoubleVar(value=2.5)
        ttk.Spinbox(rc, from_=-180.0, to=180.0, increment=0.01, format="%.2f",
                    textvariable=self.var_decl, width=8).pack(side=tk.LEFT, padx=2)
        ttk.Button(rc, text="发磁偏角", command=lambda: self._send("UiNotificationInitialMagneticDeclination", {
            "magneticDeclination": float(self.var_decl.get()),
        })).pack(side=tk.LEFT, padx=2)

        rc2 = ttk.Frame(lf1)
        rc2.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(rc2, text="校准采样(12/24)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 255, "totalPoints": 24, "calibratedPoints": 12,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rc2, text="完成成功(92分)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 92, "totalPoints": 24, "calibratedPoints": 24,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rc2, text="失败(15分)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 15, "totalPoints": 24, "calibratedPoints": 8,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="激光测距机 (Status / RangeData / Countdown)", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        rr1 = ttk.Frame(lf2)
        rr1.pack(fill=tk.X)
        ttk.Button(rr1, text="开测距电源(1)", command=lambda: self._send("UiNotificationRangeFinderStatus", {"state": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rr1, text="关测距电源(0)", command=lambda: self._send("UiNotificationRangeFinderStatus", {"state": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rr1, text="双目标(1000/1240m)", command=lambda: self._send("UiNotificationRangeData", {
            "targetCount": 2, "hasLocation": 0, "firstDistance": 1000.0, "lastDistance": 1240.0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        rr2 = ttk.Frame(lf2)
        rr2.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(rr2, text="单目标(256.4m)", command=lambda: self._send("UiNotificationRangeData", {
            "targetCount": 1, "hasLocation": 0, "firstDistance": 256.4, "lastDistance": 256.4,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rr2, text="冷却倒计时(58s)", command=lambda: self._send("UiNotificationRangeCountdown", {
            "countDown": 58,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rr2, text="清倒计时(0s)", command=lambda: self._send("UiNotificationRangeCountdown", {
            "countDown": 0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf3 = ttk.LabelFrame(tab, text="红外坏点 / 热像素参数推送", padding=6)
        lf3.pack(fill=tk.X, pady=3)
        rbp = ttk.Frame(lf3)
        rbp.pack(fill=tk.X)
        self.var_bp_def = tk.IntVar(value=120)
        self.var_bp_cnt = tk.IntVar(value=3)
        self.var_hp_val = tk.IntVar(value=12)
        ttk.Label(rbp, text="阈值:").pack(side=tk.LEFT)
        ttk.Entry(rbp, textvariable=self.var_bp_def, width=5).pack(side=tk.LEFT, padx=2)
        ttk.Button(rbp, text="发阈值", command=lambda: self._send("UiNotificationInfraredBadPixelThreshold", {
            "minValue": 0, "maxValue": 1000, "defaultValue": int(self.var_bp_def.get()),
        })).pack(side=tk.LEFT, padx=2)
        ttk.Label(rbp, text="坏点:").pack(side=tk.LEFT)
        ttk.Entry(rbp, textvariable=self.var_bp_cnt, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Button(rbp, text="发数量", command=lambda: self._send("UiNotificationInfraredBadPixelCount", {
            "badPixelCount": int(self.var_bp_cnt.get()),
        })).pack(side=tk.LEFT, padx=2)
        ttk.Label(rbp, text="热值:").pack(side=tk.LEFT)
        ttk.Entry(rbp, textvariable=self.var_hp_val, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Button(rbp, text="发热值", command=lambda: self._send("UiNotificationInfraredHotPixelRepairCorrection", {
            "value": int(self.var_hp_val.get()),
        })).pack(side=tk.LEFT, padx=2)

    # ---- Tab 4: 分划板 / 武器 / 校枪 ----
    def _build_ctrl_tab_reticle(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="分划板/校枪")

        lf1 = ttk.LabelFrame(tab, text="UiNotificationReticleOverallInfo (全局规格与开关)", padding=6)
        lf1.pack(fill=tk.X, pady=4)
        self.var_ret_guns = tk.IntVar(value=4)
        self.var_ret_styles = tk.IntVar(value=6)
        self.var_ret_colors = tk.IntVar(value=5)
        self.var_ret_vis = tk.IntVar(value=1)
        self.var_ret_rot = tk.IntVar(value=0)
        self.var_ret_luma_auto = tk.IntVar(value=1)
        self.var_ret_bal = tk.IntVar(value=1)

        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        for lbl, var in [("枪数:", self.var_ret_guns), ("样式数:", self.var_ret_styles), ("颜色数:", self.var_ret_colors)]:
            ttk.Label(r1, text=lbl).pack(side=tk.LEFT)
            ttk.Spinbox(r1, from_=1, to=20, textvariable=var, width=4).pack(side=tk.LEFT, padx=(2, 8))

        r2 = ttk.Frame(lf1)
        r2.pack(fill=tk.X, pady=(4, 2))
        ttk.Checkbutton(r2, text="显隐", variable=self.var_ret_vis).pack(side=tk.LEFT, padx=(0, 6))
        ttk.Checkbutton(r2, text="旋转跟随", variable=self.var_ret_rot).pack(side=tk.LEFT, padx=(0, 6))
        ttk.Checkbutton(r2, text="亮度自适应", variable=self.var_ret_luma_auto).pack(side=tk.LEFT, padx=(0, 6))
        ttk.Checkbutton(r2, text="弹道解算", variable=self.var_ret_bal).pack(side=tk.LEFT)

        r3 = ttk.Frame(lf1)
        r3.pack(fill=tk.X, pady=2)
        ttk.Button(r3, text="下发分划板总配置", command=self._push_reticle_overall).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="重置4枪模拟数据并下发", command=self._reset_reticle_sim).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(lf1, text="清空叠加裁剪框 (RETICLE_INFO_UPDATING count=0)",
                   command=self._clear_reticle_overlay).pack(fill=tk.X, pady=(2, 0))

        lf2 = ttk.LabelFrame(tab, text="当前模拟枪型 / 距离零位 / 手动亮度状态", padding=6)
        lf2.pack(fill=tk.BOTH, expand=True, pady=4)
        self.txt_reticle = tk.Text(lf2, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_reticle.pack(fill=tk.BOTH, expand=True)

    # ---- Tab 5: 媒体回放 / 手动应答 / 坏帧注入 / 覆盖矩阵 ----
    def _build_ctrl_tab_media_cov(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="媒体/应答/坏帧/覆盖")

        lf_res = ttk.LabelFrame(tab, text="资源路径 & 5:4 模拟媒体库", padding=6)
        lf_res.pack(fill=tk.X, pady=3)
        r0 = ttk.Frame(lf_res)
        r0.pack(fill=tk.X)
        self.var_album = tk.StringVar(value="ui/products/bs7535")
        self.var_thumb = tk.StringVar(value="mock_thumbs")
        self.var_lang_dir = tk.StringVar(value="ui/products/bs7535/lang")
        ttk.Label(r0, text="相册:").pack(side=tk.LEFT)
        ttk.Entry(r0, textvariable=self.var_album, width=16).pack(side=tk.LEFT, padx=2)
        ttk.Label(r0, text="缩略图:").pack(side=tk.LEFT)
        ttk.Entry(r0, textvariable=self.var_thumb, width=11).pack(side=tk.LEFT, padx=2)
        ttk.Button(r0, text="下发路径", command=self._send_res_paths).pack(side=tk.RIGHT)
        rm = ttk.Frame(lf_res)
        rm.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(rm, text="重置媒体库(28条)", command=self.model.reset_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rm, text="清空媒体库(0条)", command=self.model.clear_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rm, text="主控停全屏", command=lambda: self._send("UiNotificationMediaFilePlayOperate", {"action": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf1 = ttk.LabelFrame(tab, text="自定义应答内容 & 手动补发", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        self.var_ver = tk.StringVar(value=self.model.version_str)
        self.var_ssid = tk.StringVar(value=self.model.wifi_ssid)
        self.var_pwd = tk.StringVar(value=self.model.wifi_password)
        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        ttk.Label(r1, text="版本:").pack(side=tk.LEFT)
        ttk.Entry(r1, textvariable=self.var_ver, width=22).pack(side=tk.LEFT, padx=3)
        ttk.Button(r1, text="发版本响应", command=self._manual_rsp_version).pack(side=tk.RIGHT)
        r2 = ttk.Frame(lf1)
        r2.pack(fill=tk.X, pady=(3, 0))
        ttk.Label(r2, text="SSID:").pack(side=tk.LEFT)
        ttk.Entry(r2, textvariable=self.var_ssid, width=15).pack(side=tk.LEFT, padx=2)
        ttk.Entry(r2, textvariable=self.var_pwd, width=10).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="发WiFi响应", command=self._manual_rsp_wifi).pack(side=tk.RIGHT)
        r3 = ttk.Frame(lf1)
        r3.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r3, text="发NUC响应", command=lambda: self._manual_rsp_simple("MSG_4_REQ_RES_INFRARED_SD_NUC", "UiResponseInfraredSdNuc")).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="发恢复出厂响应", command=lambda: self._manual_rsp_simple("MSG_4_REQ_RES_RESTORE_FACTORY_SETTING", "UiResponseRestoreFactory")).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="发格式化响应", command=lambda: self._manual_rsp_simple("MSG_4_REQ_RES_FORMAT_DISK_PARTITION", "UiResponseFormatDisk")).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="异常坏帧注入 (验证协议接收守卫)", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        rb = ttk.Frame(lf2)
        rb.pack(fill=tk.X)
        ttk.Button(rb, text="坏帧:未知消息号", command=self._inject_bad_unknown).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rb, text="坏帧:帧头类型错位", command=self._inject_bad_concrete).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rb, text="坏帧:截断载荷", command=self._inject_bad_truncated).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf3 = ttk.LabelFrame(tab, text="协议覆盖矩阵看板 (实时统计)", padding=6)
        lf3.pack(fill=tk.BOTH, expand=True, pady=3)
        self.txt_cov = tk.Text(lf3, height=9, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_cov.pack(fill=tk.BOTH, expand=True)

    # ---- 右侧 Tabs ----
    def _build_geo_canvas_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="模拟器实景 & 空间透视")

        ctrl = ttk.Frame(tab)
        ctrl.pack(fill=tk.X, pady=(0, 4))
        self.var_show_screen = tk.BooleanVar(value=True)
        self.var_show_wireframe = tk.BooleanVar(value=False)
        self.var_show_hidden = tk.BooleanVar(value=False)
        self.var_show_unclipped = tk.BooleanVar(value=False)
        ttk.Checkbutton(ctrl, text="显示模拟器实景", variable=self.var_show_screen,
                        command=self._on_screen_toggle).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Checkbutton(ctrl, text="叠加控件线框", variable=self.var_show_wireframe,
                        command=self._redraw_canvas).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Checkbutton(ctrl, text="显示隐藏控件", variable=self.var_show_hidden,
                        command=self._redraw_canvas).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Checkbutton(ctrl, text="显示未裁剪原始框", variable=self.var_show_unclipped,
                        command=self._redraw_canvas).pack(side=tk.LEFT, padx=(0, 8))

        self.var_selected_info = tk.StringVar(value="点击画布中的任意控件或控件树行查看精确坐标与尺寸 (1280x1024)")
        ttk.Entry(tab, textvariable=self.var_selected_info, state="readonly").pack(fill=tk.X, pady=(0, 4))

        self.canvas = tk.Canvas(tab, bg="#14181E", highlightthickness=1, highlightbackground="#444")
        self.canvas.pack(fill=tk.BOTH, expand=True)
        self.canvas.bind("<Configure>", lambda _e: self._schedule_redraw())
        self.canvas.bind("<Button-1>", self._on_canvas_click)

    def _build_geo_audit_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="位置与大小合理性体检")
        self.txt_audit = tk.Text(tab, font=("Consolas", 10), wrap=tk.WORD)
        sc = ttk.Scrollbar(tab, orient=tk.VERTICAL, command=self.txt_audit.yview)
        self.txt_audit.configure(yscrollcommand=sc.set)
        sc.pack(side=tk.RIGHT, fill=tk.Y)
        self.txt_audit.pack(fill=tk.BOTH, expand=True)

    def _build_geo_tree_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="LVGL 控件树 & STATE_DUMP")

        fbar = ttk.Frame(tab)
        fbar.pack(fill=tk.X, pady=(0, 4))
        ttk.Label(fbar, text="过滤(路径/文本):").pack(side=tk.LEFT)
        self.var_tree_filter = tk.StringVar()
        ent = ttk.Entry(fbar, textvariable=self.var_tree_filter, width=28)
        ent.pack(side=tk.LEFT, padx=4)
        ent.bind("<KeyRelease>", lambda _e: self._populate_tree())

        pane = ttk.PanedWindow(tab, orient=tk.HORIZONTAL)
        pane.pack(fill=tk.BOTH, expand=True)
        tree_f = ttk.Frame(pane)
        pane.add(tree_f, weight=3)
        cols = ("cls", "x", "y", "w", "h", "rx", "ry", "vis", "text")
        self.tree = ttk.Treeview(tree_f, columns=cols, show="tree headings")
        self.tree.heading("#0", text="节点路径")
        self.tree.column("#0", width=180)
        for c, w in [("cls", 50), ("x", 45), ("y", 45), ("w", 48), ("h", 48), ("rx", 42), ("ry", 42), ("vis", 42), ("text", 180)]:
            self.tree.heading(c, text=c)
            self.tree.column(c, width=w, anchor=tk.W if c in ("cls", "text") else tk.E)
        sc = ttk.Scrollbar(tree_f, orient=tk.VERTICAL, command=self.tree.yview)
        self.tree.configure(yscrollcommand=sc.set)
        sc.pack(side=tk.RIGHT, fill=tk.Y)
        self.tree.pack(fill=tk.BOTH, expand=True)
        self.tree.bind("<<TreeviewSelect>>", self._on_tree_select)

        st_f = ttk.LabelFrame(pane, text="STATE_DUMP 业务态", padding=4)
        pane.add(st_f, weight=1)
        self.txt_state = tk.Text(st_f, width=34, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_state.pack(fill=tk.BOTH, expand=True)

    def _build_log_panel(self, parent):
        tb = ttk.Frame(parent, padding=(0, 2))
        tb.pack(fill=tk.X)
        ttk.Label(tb, text="后台双向报文流水 & 主控处理日志 (同步实时输出到控制台)",
                  font=("Microsoft YaHei UI", 9, "bold")).pack(side=tk.LEFT)
        ttk.Button(tb, text="导出测试报告(.md)", command=self._export_report).pack(side=tk.RIGHT, padx=2)
        ttk.Button(tb, text="清空日志", command=self._clear_logs).pack(side=tk.RIGHT, padx=2)

        pane = ttk.PanedWindow(parent, orient=tk.HORIZONTAL)
        pane.pack(fill=tk.BOTH, expand=True)
        lf = ttk.Frame(pane)
        pane.add(lf, weight=3)
        self.log_tree = ttk.Treeview(lf, columns=("time", "dir", "summary"), show="headings")
        for col, title, w in [("time", "时间", 90), ("dir", "方向", 80), ("summary", "消息与处理摘要", 680)]:
            self.log_tree.heading(col, text=title)
            self.log_tree.column(col, width=w, anchor=tk.W)
        self.log_tree.tag_configure("TX->UI", foreground="#0055CC")
        self.log_tree.tag_configure("RX<-UI", foreground="#007A33")
        self.log_tree.tag_configure("HANDLE", foreground="#006677")
        self.log_tree.tag_configure("REJECT", foreground="#CC0000")
        self.log_tree.tag_configure("INFO", foreground="#555555")
        sc = ttk.Scrollbar(lf, orient=tk.VERTICAL, command=self.log_tree.yview)
        self.log_tree.configure(yscrollcommand=sc.set)
        sc.pack(side=tk.RIGHT, fill=tk.Y)
        self.log_tree.pack(fill=tk.BOTH, expand=True)
        self.log_tree.bind("<<TreeviewSelect>>", self._on_log_select)

        df = ttk.LabelFrame(pane, text="选中报文解析详情 (结构体字段 & Hex)", padding=4)
        pane.add(df, weight=2)
        self.txt_log_detail = tk.Text(df, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_log_detail.pack(fill=tk.BOTH, expand=True)

    # ------------------------------------------------------------------
    # 连接与轮询
    # ------------------------------------------------------------------
    def _sync_policy(self):
        self.model.auto_reply = bool(self.var_auto_reply.get())
        self.model.closed_loop = bool(self.var_closed_loop.get())
        self.model.result_code = int(self.var_result.get().split(":")[0])
        self.model.live_sensor_sim = bool(self.var_live_sim.get())

    def start_and_connect_sim(self):
        self.stop_sim()
        if not os.path.isfile(self.exe_path):
            messagebox.showerror("找不到模拟器", "未找到可执行文件:\n%s" % self.exe_path)
            return
        try:
            port = int(self.var_port.get().strip())
        except ValueError:
            port = self.default_port
        lang = self.var_lang.get().split(":")[0]
        sp = self.var_selfpass.get().split(":")[0]
        args = ["-W", str(CANVAS_W), "-H", str(CANVAS_H), "-l", lang, "-p", sp, "--host-port", str(port)]
        try:
            self.sim = simproc.SimProc(self.exe_path, args, headless=False)
            self.sim.start_and_connect()
            self.model.attach(self.sim)
            self._sync_policy()
            hello = self.sim.hello()
            self.model._emit("INFO", "已启动并连接 BS7535 模拟器 port=%d" % self.sim.port, hello)
            self.model.send_initial_mock_snapshot(
                album=self.var_album.get(), thumb=self.var_thumb.get(),
                translate=self.var_lang_dir.get(), start_selftest=(sp == "1"),
            )
            self.model.drain_and_handle(settle=0.2)
            self.refresh_inspection()
        except Exception as exc:
            self.stop_sim()
            messagebox.showerror("启动/连接失败", str(exc))

    def connect_existing_sim(self):
        self.stop_sim()
        try:
            port = int(self.var_port.get().strip())
            self.sim = simproc.SimProc.connect_existing(port)
            self.model.attach(self.sim)
            self._sync_policy()
            hello = self.sim.hello()
            self.model._emit("INFO", "已连接外部 BS7535 模拟器 port=%d" % port, hello)
            self.model.send_initial_mock_snapshot(
                album=self.var_album.get(), thumb=self.var_thumb.get(),
                translate=self.var_lang_dir.get(), start_selftest=False,
            )
            self.model.drain_and_handle(settle=0.2)
            self.refresh_inspection()
        except Exception as exc:
            self.stop_sim()
            messagebox.showerror("连接失败", str(exc))

    def stop_sim(self):
        if self.sim is not None:
            try:
                self.sim.stop(graceful=True)
            except Exception:
                pass
            self.sim = None
            self.model.attach(None)
            self.model._emit("INFO", "已断开并停止 BS7535 模拟器")
        self._screen_photo = None
        self._last_frame_ppm = None
        self._last_frame_dims = (0, 0)
        self._refresh_coverage_banner()

    def _on_close(self):
        self.stop_sim()
        self.root.destroy()

    def _poll_loop(self):
        while True:
            try:
                entry = self._log_queue.get_nowait()
            except queue.Empty:
                break
            idx = len(self._log_entries)
            self._log_entries.append(entry)
            iid = self.log_tree.insert("", tk.END, values=(entry["time"], entry["direction"], entry["summary"]),
                                       tags=(entry["direction"],), iid=str(idx))
            self.log_tree.see(iid)
            self._refresh_coverage_banner()

        if self._auto_suite_done:
            self._auto_suite_done = False
            self._sync_policy()
            self._schedule_refresh(30)

        if self.sim is not None and not self._auto_suite_running:
            try:
                handled = self.model.poll_and_handle()
                if handled and self.var_auto_geo.get():
                    self._schedule_refresh(60)
            except simproc.SimDied as exc:
                self.model._emit("REJECT", "模拟器连接断开: %s" % exc)
                self.sim.close()
                self.sim = None
            except Exception as exc:
                self.model._emit("REJECT", "轮询异常: %s" % exc)

        self.root.after(40, self._poll_loop)

    def _sim_tick(self):
        if self.sim is not None and not self._auto_suite_running and not self._refreshing:
            try:
                was_st = bool(self.model.selftest_sim.get("active"))
                if self.model.tick_simulations() and self.var_auto_geo.get():
                    self._schedule_refresh(80)
                    if was_st and not self.model.selftest_sim.get("active"):
                        self.root.after(1250, lambda: self._schedule_refresh(40))
            except Exception:
                pass
        self.root.after(300, self._sim_tick)

    def _record_tick(self):
        if self.sim is not None and not self._auto_suite_running and self.var_rec_auto.get():
            self._record_timer_sec += 1
            try:
                self.model.send_notify("UiNotificationRecordStatus", {
                    "countUpTime": self._record_timer_sec,
                })
            except Exception:
                pass
        self.root.after(1000, self._record_tick)

    def _on_model_log(self, entry):
        self._log_queue.put(entry)

    def _ensure_connected(self):
        if self.sim is None:
            messagebox.showwarning("未连接", "请先点击【启动并连接 UI】或【连接已有端口】。")
            return False
        return True

    def _send(self, struct_name, values):
        if not self._ensure_connected():
            return
        self._sync_policy()
        try:
            self.model.send_notify(struct_name, values)
            self.root.after(30, self._post_send_pump)
        except Exception as exc:
            messagebox.showerror("发送失败", str(exc))

    def _post_send_pump(self):
        if self.sim is None or self._auto_suite_running:
            return
        try:
            self.model.poll_and_handle()
        except Exception:
            pass
        if self.var_auto_geo.get():
            self._schedule_refresh(60)

    # ------------------------------------------------------------------
    # 控制面板动作
    # ------------------------------------------------------------------
    def _send_key(self, code):
        self._send("UiNotificationKeyEventInfo", {
            "inMenu": self.var_in_menu.get(), "keyCode": code, "keyEvent": 1,
        })

    def _on_remote_hotkey(self, action):
        if self.sim is None:
            return
        focus = self.root.focus_get()
        if isinstance(focus, (tk.Entry, ttk.Entry, tk.Text, ttk.Spinbox, ttk.Combobox)):
            return
        if action == "up":
            self._send_key(0)
        elif action == "down":
            self._send_key(1)
        elif action == "enter":
            self._send_key(4)
        elif action == "esc":
            self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 0})
        return "break"

    def _send_ability(self):
        vals = {k: int(v.get()) for k, v in self.ab_vars.items()}
        vals.update({
            "lowLightVideoInputCount": 0,
            "remoteVideoInputCount": 0,
            "remoteDisplayCount": 0,
            "audioInputCount": 1,
            "audioOutputCount": 1,
            "usbCount": 1,
            "gnssCount": 0,
            "panTiltCount": 0,
        })
        self._send("UiNotificationDeviceAbility", vals)

    def _preset_ability(self, full):
        for k, v in self.ab_vars.items():
            if k in ("compassCount", "rangeFinderCount", "wifiCount", "bleCount", "sleCount"):
                v.set(1 if full else 0)
            else:
                v.set(1)
        if self.sim is not None:
            self._send_ability()

    def _send_self_test(self):
        items = [int(v.get()) for v in self.st_vars] + [0]
        self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": int(self.var_st_state.get()),
            "selfItem": items,
            "reserved": 0,
        })

    def _start_selftest_sim(self):
        if not self._ensure_connected():
            return
        self._sync_policy()
        self.model.start_selftest_sim()
        self.root.after(40, self._post_send_pump)

    def _send_res_paths(self):
        if not self._ensure_connected():
            return
        self.model.send_resource_paths(self.var_album.get(), self.var_thumb.get(),
                                       translate=self.var_lang_dir.get())
        self.root.after(40, self._post_send_pump)

    def _push_full_a01_sample(self):
        if not self._ensure_connected():
            return
        self.model.send_notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
        self.model.send_notify("UiNotificationRangeFinderStatus", {"state": 1})
        self.model.send_notify("UiNotificationRangeData", {
            "targetCount": 2, "hasLocation": 0, "firstDistance": 1000.0, "lastDistance": 1240.0,
        })
        self.model.send_notify("UiNotificationRangeCountdown", {"countDown": 58})
        self.model.send_notify("UiNotificationCompassData", {"yaw": 358.0, "pitch": 0.0, "roll": 0.0})
        self.model.send_notify("UiNotificationRecordStatus", {"countUpTime": 83})
        self.model.send_notify("UiNotificationCaptureStatus", {"action": 1})
        self.model.send_notify("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": 62, "externalPower": 0, "batteryPercent": 86, "sdAvailableGB": 30.1,
        })
        self.model.send_notify("UiNotificationDeviceStatus", {"wifi": 1, "bluetooth": 1, "sle": 0})
        self.model.send_notify("UiNotificationVideoZoomInfo", {"zoomValue": 4.0, "precision": 1})
        self.model.send_notify("UiNotificationInfraredPseudoColorMode", {"mode": 0})
        self.model.send_notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
        self.root.after(40, self._post_send_pump)

    def _on_compass_slide(self):
        if self.var_live_compass.get() and self.sim is not None:
            self._send_compass()

    def _send_compass(self):
        self._send("UiNotificationCompassData", {
            "yaw": float(self.var_yaw.get()),
            "pitch": float(self.var_pitch.get()),
            "roll": float(self.var_roll.get()),
        })

    def _push_reticle_overall(self):
        if not self._ensure_connected():
            return
        self._sync_policy()
        self.model.send_reticle_overall(
            gun_count=int(self.var_ret_guns.get()),
            style_count=int(self.var_ret_styles.get()),
            color_count=int(self.var_ret_colors.get()),
            visible=int(self.var_ret_vis.get()),
            rotate=int(self.var_ret_rot.get()),
            luma_auto=int(self.var_ret_luma_auto.get()),
            ballistic=int(self.var_ret_bal.get()),
        )
        self.root.after(40, self._post_send_pump)

    def _reset_reticle_sim(self):
        self.model.reset_reticle_profiles()
        self.var_ret_guns.set(self.model.reticle["gun_count"])
        self.var_ret_styles.set(self.model.reticle["style_count"])
        self.var_ret_colors.set(self.model.reticle["color_count"])
        self.var_ret_vis.set(self.model.reticle["visible"])
        self.var_ret_rot.set(self.model.reticle["rotate"])
        self.var_ret_luma_auto.set(self.model.reticle["luma_auto"])
        self.var_ret_bal.set(self.model.reticle["ballistic"])
        if self.sim is not None:
            self.model.send_reticle_overall()
            self.root.after(40, self._post_send_pump)
        else:
            self._refresh_coverage_banner()

    def _clear_reticle_overlay(self):
        if not self._ensure_connected():
            return
        self.model.send_reticle_update(())
        self.root.after(40, self._post_send_pump)

    def _manual_rsp_version(self):
        if not self._ensure_connected():
            return
        self._sync_policy()
        self.model.version_str = self.var_ver.get().strip()
        msg_id, mtext = link.encode_rsp_version(int(self.model.result_code) & 0xFF, self.model.version_str)
        self.model.send_raw_response("MSG_4_REQ_RES_GET_VERSION_INFO", msg_id, mtext,
                                     {"result": int(self.model.result_code), "version": self.model.version_str})

    def _manual_rsp_wifi(self):
        if not self._ensure_connected():
            return
        self._sync_policy()
        self.model.wifi_ssid = self.var_ssid.get().strip()
        self.model.wifi_password = self.var_pwd.get().strip()
        msg_id, mtext = link.encode_rsp_wifi(
            int(self.model.result_code) & 0xFF,
            self.model.wifi_ssid, self.model.wifi_password, self.model.wifi_url,
        )
        self.model.send_raw_response("MSG_4_REQ_RES_GET_WIFI_INFO", msg_id, mtext, {
            "result": int(self.model.result_code), "ssid": self.model.wifi_ssid,
            "password": self.model.wifi_password, "url": self.model.wifi_url,
        })

    def _manual_rsp_simple(self, msg_name, struct_name):
        if not self._ensure_connected():
            return
        self._sync_policy()
        self.model.send_response_struct(msg_name, struct_name, {"result": int(self.model.result_code) & 0xFF})

    def _inject_bad_unknown(self):
        if not self._ensure_connected():
            return
        ok, detail = self.sim.push_ipc(0x00010203, b"", ())
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(未知消息号) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    def _inject_bad_concrete(self):
        if not self._ensure_connected():
            return
        msg_id = link.find_msg("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", exact=True)
        body = link.pack_struct("UiNotificationVideoZoomInfo", {"zoomValue": 2.0, "precision": 0}, header=True)
        bad_hdr = link.encode_header(0, 0x0999)
        ok, detail = self.sim.push_raw_frame(msg_id, bad_hdr + body[link.IPC_HEADER_BYTES:])
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(concreteMsgType错位) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    def _inject_bad_truncated(self):
        if not self._ensure_connected():
            return
        msg_id = link.find_msg("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", exact=True)
        bad_hdr = link.encode_header(0, link.CONCRETE_MSG_TYPES["UiNotificationVideoZoomInfo"])
        ok, detail = self.sim.push_raw_frame(msg_id, bad_hdr)
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(截断载荷) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    # ------------------------------------------------------------------
    # 实景 & 几何绘制
    # ------------------------------------------------------------------
    def _preview_scale(self, fb_w, fb_h):
        w = self.canvas.winfo_width()
        h = self.canvas.winfo_height()
        if w <= 1:
            try:
                w = int(float(self.canvas.cget("width")))
            except Exception:
                w = MAX_PREVIEW_W + 24
        if h <= 1:
            try:
                h = int(float(self.canvas.cget("height")))
            except Exception:
                h = MAX_PREVIEW_H + 24
        can_w = max(200, w - 24)
        can_h = max(200, h - 24)
        return min(
            MAX_PREVIEW_W / float(fb_w),
            MAX_PREVIEW_H / float(fb_h),
            can_w / float(fb_w),
            can_h / float(fb_h),
        )

    def _target_preview_size(self, fb_w, fb_h):
        scale = self._preview_scale(fb_w, fb_h)
        dst_w = max(80, min(MAX_PREVIEW_W, int(round(fb_w * scale))))
        dst_h = max(64, min(MAX_PREVIEW_H, int(round(fb_h * scale))))
        return dst_w, dst_h

    def _fetch_frame(self, timeout=1.5):
        if self.sim is None or self._frame_fetching:
            return False
        dst_w, dst_h = self._target_preview_size(CANVAS_W, CANVAS_H)
        self._frame_fetching = True
        try:
            ppm = self.sim.frame(dst_w, dst_h, timeout=timeout)
        except Exception:
            return False
        finally:
            self._frame_fetching = False
        if not ppm or not ppm.startswith(b"P6\n"):
            return False
        try:
            photo = tk.PhotoImage(data=ppm)
        except Exception:
            return False
        self._last_frame_ppm = ppm
        self._screen_photo = photo
        self._last_frame_dims = (photo.width(), photo.height())
        return True

    def _on_screen_toggle(self):
        if self.var_show_screen.get() and self.sim is not None:
            self._fetch_frame(timeout=1.5)
        self._redraw_canvas()

    def _screen_tick(self):
        if (
            self.sim is not None
            and not self._refreshing
            and not self._frame_fetching
            and not self._auto_suite_running
            and self.var_show_screen.get()
        ):
            try:
                cur_tab = self.nb_geo.index(self.nb_geo.select())
            except Exception:
                cur_tab = -1
            if cur_tab == 0 and self._fetch_frame(timeout=0.8):
                self._redraw_canvas()
        self.root.after(600, self._screen_tick)

    def _schedule_redraw(self):
        if self._redraw_job is not None:
            try:
                self.root.after_cancel(self._redraw_job)
            except Exception:
                pass
        self._redraw_job = self.root.after(50, self._run_scheduled_redraw)

    def _run_scheduled_redraw(self):
        self._redraw_job = None
        if (
            self.sim is not None
            and not self._refreshing
            and not self._frame_fetching
            and not self._auto_suite_running
            and self.var_show_screen.get()
            and self._last_audit
        ):
            tw, th = self._target_preview_size(CANVAS_W, CANVAS_H)
            lw, lh = self._last_frame_dims
            if abs(tw - lw) > 8 or abs(th - lh) > 8:
                self._fetch_frame(timeout=1.0)
        self._redraw_canvas()

    def _schedule_refresh(self, delay_ms=60):
        if self._refresh_job is not None:
            try:
                self.root.after_cancel(self._refresh_job)
            except Exception:
                pass
        self._refresh_job = self.root.after(delay_ms, self._run_scheduled_refresh)

    def _run_scheduled_refresh(self):
        self._refresh_job = None
        self.refresh_inspection()

    def refresh_inspection(self):
        if self.sim is None or self._refreshing or self._auto_suite_running:
            return
        self._refreshing = True
        try:
            self.model.poll_and_handle()
            dump = self.sim.geo(timeout=3.0)
            state = self.sim.state(timeout=2.0)
        except Exception as exc:
            self.model._emit("REJECT", "抓取几何/状态失败: %s" % exc)
            return
        finally:
            self._refreshing = False

        audit = geo.audit_geometry(dump, canvas_w=CANVAS_W, canvas_h=CANVAS_H, fb_w=CANVAS_W, fb_h=CANVAS_H)
        self._last_dump = dump
        self._last_audit = audit
        self._last_state = state
        self._node_by_path = {n.path: n for n in audit["nodes"]}

        if self.var_show_screen.get():
            self._fetch_frame(timeout=1.5)

        self._redraw_canvas()
        self._populate_audit()
        self._populate_tree()
        self._populate_state()
        self._refresh_coverage_banner()

    def _redraw_canvas(self):
        self.canvas.delete("all")
        self._canvas_items.clear()
        self._hit_boxes = []
        if not self._last_audit:
            return

        audit = self._last_audit
        cinfo = audit["canvas"]
        fb_w, fb_h = cinfo["fb_w"], cinfo["fb_h"]
        can_w = max(200, self.canvas.winfo_width() - 24)
        can_h = max(200, self.canvas.winfo_height() - 24)
        show_screen = bool(self.var_show_screen.get() and self._screen_photo is not None)
        if show_screen:
            # 线框坐标与 PhotoImage 像素 1:1 严格对齐（受 3MB 抓帧限制预览不超过 960x768）
            scale = float(self._screen_photo.width()) / float(fb_w)
        else:
            scale = min(can_w / float(fb_w), can_h / float(fb_h))
        ox = (self.canvas.winfo_width() - fb_w * scale) / 2.0
        oy = (self.canvas.winfo_height() - fb_h * scale) / 2.0

        def sx(px):
            return ox + px * scale

        def sy(py):
            return oy + py * scale

        show_wireframe = bool(self.var_show_wireframe.get()) or (not self.var_show_screen.get()) or (self._screen_photo is None)
        if show_screen:
            self.canvas.create_rectangle(sx(0), sy(0), sx(fb_w), sy(fb_h), outline="#555555", width=1, fill="#000000")
            self.canvas.create_image(ox, oy, anchor=tk.NW, image=self._screen_photo)
        else:
            self.canvas.create_rectangle(sx(0), sy(0), sx(fb_w), sy(fb_h), outline="#666666", width=2, fill="#1B212A")

        show_hidden = self.var_show_hidden.get()
        show_unclipped = self.var_show_unclipped.get()
        oob_set = set(audit["out_of_bounds"])

        for n in sorted(audit["nodes"], key=lambda x: x.depth):
            if n.root_name == "sys":
                continue
            if n.hidden and not show_hidden:
                continue
            if n.w <= 0 or n.h <= 0:
                continue
            if show_unclipped:
                x1, y1, x2, y2 = n.x, n.y, n.right, n.bottom
            else:
                rect, _ = geo.clipped_box(n)
                if rect is None:
                    continue
                x1, y1, x2, y2 = rect
            if x2 <= x1 or y2 <= y1:
                continue

            rx1, ry1, rx2, ry2 = sx(x1), sy(y1), sx(x2), sy(y2)
            area = (x2 - x1) * (y2 - y1)
            self._hit_boxes.append((rx1, ry1, rx2, ry2, n, area))

            is_sel = (self._selected_path == n.path)
            is_err = any(n.path in msg for msg in oob_set)
            if not show_wireframe and not is_sel and not is_err:
                continue

            if is_sel:
                color, width = "#00FFFF", 3
            elif is_err:
                color, width = "#FF3B30", 2
            elif n.root_name == "top":
                color, width = "#B266FF", 1
            elif n.cls == "label":
                color, width = "#30D158", 1
            elif n.cls == "image":
                color, width = "#FF9F0A", 1
            else:
                color, width = "#4DA3FF", 1

            dash = (2, 2) if n.hidden else None
            cid = self.canvas.create_rectangle(rx1, ry1, rx2, ry2, outline=color, width=width, dash=dash)
            self._canvas_items[cid] = (n, area)

            if show_wireframe and n.cls == "label" and (n.text or "").strip() and (x2 - x1) * scale >= 24:
                self.canvas.create_text(
                    rx1 + 3, ry1 + 2, anchor=tk.NW,
                    text=n.text[:16], fill="#D8F5DF", font=("Arial", 7),
                )

    def _on_canvas_click(self, event):
        hits = [
            (area, -n.depth, n)
            for (rx1, ry1, rx2, ry2, n, area) in self._hit_boxes
            if (rx1 - 2) <= event.x <= (rx2 + 2) and (ry1 - 2) <= event.y <= (ry2 + 2)
        ]
        if not hits:
            return
        hits.sort(key=lambda item: (item[0], item[1]))
        self._select_node(hits[0][2], from_tree=False)

    def _select_node(self, node, from_tree=False):
        if self._selecting:
            return
        self._selecting = True
        try:
            self._selected_path = node.path
            self.var_selected_info.set(
                "%s | %s | pos=(%d,%d) size=%dx%d | rb=(%d,%d) rel=(%d,%d) | %s" % (
                    node.path, node.cls, node.x, node.y, node.w, node.h,
                    node.right, node.bottom, node.rx, node.ry,
                    repr(node.text) if node.text else ("hidden" if node.hidden else "visible"),
                )
            )
            if not from_tree and self.tree.exists(node.path):
                if self.tree.selection() != (node.path,):
                    self.tree.selection_set(node.path)
                self.tree.see(node.path)
            self._redraw_canvas()
        finally:
            self._selecting = False

    def _populate_audit(self):
        self.txt_audit.delete("1.0", tk.END)
        a = self._last_audit
        if not a:
            return
        lines = [
            "=== BS7535 界面空间位置与大小合理性体检 ===",
            "当前识别屏幕: %s | 总结论: %s" % (a["screen_kind"], "PASS" if a["ok"] else "FAIL"),
            "画布: %dx%d | 节点=%d" % (a["canvas"]["w"], a["canvas"]["h"], a["stats"].get("nodes", 0)),
            "",
            "--- [1] 绝对红线错误 (越界 / 坐标错位 / 锚点异常: %d) ---" % len(a["errors"]),
        ]
        lines.extend(("  [FAIL] " + e for e in a["errors"]) if a["errors"] else ["  (无错误)"])
        lines.extend(["", "--- [2] layout_metrics.h 关键布局锚点 ---"])
        for anc in a["anchors"]:
            tag = "OK  " if anc["ok"] else "FAIL"
            lines.append("  [%s] %-18s 期望(%s) | 实测(%s)" % (tag, anc["name"], anc["expected"], anc["actual"]))
        lines.extend(["", "--- [3] 告警 (%d) ---" % len(a["warnings"])])
        lines.extend(("  [WARN] " + w for w in a["warnings"][:60]) if a["warnings"] else ["  (无告警)"])
        self.txt_audit.insert("1.0", "\n".join(lines))

    def _populate_tree(self):
        for iid in self.tree.get_children():
            self.tree.delete(iid)
        if not self._last_audit:
            return
        flt = self.var_tree_filter.get().strip().lower()
        for n in self._last_audit["nodes"]:
            if flt and flt not in n.path.lower() and flt not in (n.text or "").lower():
                continue
            self.tree.insert("", tk.END, iid=n.path, text=n.path, values=(
                n.cls, n.x, n.y, n.w, n.h, n.rx, n.ry, "H" if n.hidden else "V", n.text,
            ))

    def _on_tree_select(self, _e):
        if self._selecting:
            return
        sel = self.tree.selection()
        if not sel:
            return
        node = self._node_by_path.get(sel[0])
        if node is not None:
            self._select_node(node, from_tree=True)

    def _populate_state(self):
        self.txt_state.delete("1.0", tk.END)
        if self._last_state is not None:
            self.txt_state.insert("1.0", json.dumps(self._last_state, indent=2, ensure_ascii=False))

    def _refresh_coverage_banner(self):
        cov = self.model.coverage_summary()
        geo_txt = "未抓取"
        if self._last_audit:
            geo_txt = "PASS(%d错/%d警)" % (len(self._last_audit["errors"]), len(self._last_audit["warnings"]))
        conn = ("已连接:%d" % self.sim.port) if self.sim else "未连接"
        self.var_status.set(
            "%s | 通知 %d/%d | 请求 %d/%d | 响应 %d/%d | 几何 %s" % (
                conn, cov["notify_done"], cov["notify_total"],
                cov["req_done"], cov["req_total"],
                cov["rsp_done"], cov["rsp_total"], geo_txt,
            )
        )
        self.txt_cov.delete("1.0", tk.END)
        self.txt_cov.insert("1.0", "\n".join([
            "入站通知 (%d/%d) 尚未触发:" % (cov["notify_done"], cov["notify_total"]),
            "  " + (", ".join(cov["notify_missing"]) or "(全部已覆盖)"),
            "",
            "出站请求 (%d/%d) 尚未触发:" % (cov["req_done"], cov["req_total"]),
            "  " + (", ".join(cov["req_missing"]) or "(全部已覆盖)"),
            "",
            "订阅响应 (%d/%d) 尚未覆盖:" % (cov["rsp_done"], cov["rsp_total"]),
            "  " + (", ".join(cov["rsp_missing"]) or "(全部已覆盖)"),
        ]))
        ret = self.model.reticle
        ret_lines = [
            "当前枪: G%d (默认 G%d) | 枪数=%d 样式=%d 颜色=%d | 显=%d 旋=%d 自适应=%d 手动=%d%% 弹道=%d" % (
                ret["cur_weapon"], ret["default_weapon"], ret["gun_count"],
                ret["style_count"], ret["color_count"], ret["visible"],
                ret["rotate"], ret["luma_auto"], ret["manual_luma"], ret["ballistic"],
            ),
            "",
        ]
        for i, w in enumerate(ret["weapons"][:ret["gun_count"]], start=1):
            d_str = ", ".join(
                "%s%dm(rel=%d,%d)" % ("*" if j == w["default_dist_idx"] else "", it["dist"], it["rel_x"], it["rel_y"])
                for j, it in enumerate(w["items"], start=1)
            )
            ret_lines.append("G%d [S%d C%d def=#%d]: %s" % (i, w["style"], w["color"], w["default_dist_idx"], d_str))
        self.txt_reticle.delete("1.0", tk.END)
        self.txt_reticle.insert("1.0", "\n".join(ret_lines))

    def _on_log_select(self, _e):
        sel = self.log_tree.selection()
        if not sel:
            return
        try:
            idx = int(sel[0])
        except (ValueError, TypeError):
            return
        if idx < 0 or idx >= len(self._log_entries):
            return
        entry = self._log_entries[idx]

        def _json_fallback(obj):
            if isinstance(obj, (bytes, bytearray)):
                return link.format_hex(bytes(obj))
            return repr(obj)

        text = json.dumps(entry, indent=2, ensure_ascii=False, default=_json_fallback)
        self.txt_log_detail.delete("1.0", tk.END)
        self.txt_log_detail.insert("1.0", text)

    def _clear_logs(self):
        self._log_entries.clear()
        for iid in self.log_tree.get_children():
            self.log_tree.delete(iid)
        self.txt_log_detail.delete("1.0", tk.END)

    def _export_report(self):
        path = filedialog.asksaveasfilename(
            title="导出 BS7535 测试报告", defaultextension=".md",
            filetypes=[("Markdown", "*.md"), ("All Files", "*.*")],
        )
        if not path:
            return
        cov = self.model.coverage_summary()
        lines = [
            "# BS7535 主控交互测试报告 (%s)" % datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
            "",
            "## 1. 协议覆盖统计",
            "- 入站通知: %d/%d" % (cov["notify_done"], cov["notify_total"]),
            "- 出站请求: %d/%d" % (cov["req_done"], cov["req_total"]),
            "- 订阅响应: %d/%d" % (cov["rsp_done"], cov["rsp_total"]),
            "",
        ]
        if self._last_audit:
            lines.extend([
                "## 2. 最新几何审计 (%s)" % self._last_audit["screen_kind"],
                "- 总结论: %s (错误 %d / 告警 %d)" % (
                    "PASS" if self._last_audit["ok"] else "FAIL",
                    len(self._last_audit["errors"]),
                    len(self._last_audit["warnings"]),
                ),
                "",
            ])
        lines.append("## 3. 近期报文摘要 (最后 200 条)")
        for e in self._log_entries[-200:]:
            lines.append("- `[%s][%s]` %s" % (e["time"], e["direction"], e["summary"]))
        with open(path, "w", encoding="utf-8") as fp:
            fp.write("\n".join(lines) + "\n")
        self.model._emit("INFO", "已导出测试报告 -> %s" % path)

    def run_auto_walkthrough(self):
        if not self._ensure_connected() or self._auto_suite_running:
            return
        if self._refresh_job is not None:
            try:
                self.root.after_cancel(self._refresh_job)
            except Exception:
                pass
            self._refresh_job = None
        self._auto_suite_done = False
        self._auto_suite_running = True
        self.model._emit("INFO", "开始执行 BS7535 一键全功能遍历测试 (6 大自动化模块)...")

        def worker():
            try:
                from workflows import run_auto

                def emit(event, payload):
                    if event == "case_started":
                        self.model._emit("INFO", ">>> 运行模块: %s" % payload.get("name", ""))

                report = run_auto(self.model, self.sim, emit=emit)
                fails = report.get("failures", [])
                for fail_item in fails[:20]:
                    self.model._emit("REJECT", "  FAIL %s -> %s" % (fail_item["name"], fail_item["detail"]), fail_item)
                self.model._emit(
                    "INFO" if not fails else "REJECT",
                    "BS7535 遍历完成: 检查项 %d, 失败 %d" % (len(report.get("checks", [])), len(fails)),
                    {"failures": fails[:20]},
                )
            except Exception as exc:
                self.model._emit("REJECT", "全自动遍历异常: %s" % exc)
            finally:
                self._auto_suite_running = False
                self._auto_suite_done = True

        threading.Thread(target=worker, daemon=True).start()


def run_selftest():
    root = tk.Tk()
    root.withdraw()
    app = BsHostSimulatorApp(root, auto_start=False)
    app._refresh_coverage_banner()

    # 1. 验证全部 28 条入站通知打包
    for msg_name, struct_name, _desc in host_model.BS7535_SUBSCRIBED_NOTIFICATIONS:
        msg_id = link.find_msg(msg_name, exact=True)
        if struct_name == "UiNotificationResourcePathInfo":
            mid, mtext = link.encode_notify_resource_paths("a", "b", "c", "d")
            assert mid == msg_id and len(mtext) > 22
        elif struct_name == "UiNotificationReticleInfoUpdate":
            assert msg_id > 0
        else:
            body = link.pack_struct(struct_name, {}, header=True, strict=True)
            frame = link.ipc_message(msg_id, body[link.IPC_HEADER_BYTES:])
            assert len(frame) >= 26

    # 2. 验证 1280x1024 抓帧预览严格限制在 <= 960x768 (3MB 安全区)
    app.canvas.config(width=1400, height=1100)
    root.update_idletasks()
    tw, th = app._target_preview_size(CANVAS_W, CANVAS_H)
    assert (tw, th) == (MAX_PREVIEW_W, MAX_PREVIEW_H), (tw, th)

    # 3. 验证 BS7535 1280x1024 几何审计、实景画布、点击命中与控件树联动
    synthetic = {
        "roots": [{
            "name": "screen", "x": 0, "y": 0, "w": 1280, "h": 1024,
            "nodes": [
                {"p": "0", "cls": "obj", "x": 0, "y": 0, "w": 1280, "h": 64, "rx": 0, "ry": 0},
                {"p": "1", "cls": "obj", "x": 0, "y": 960, "w": 1280, "h": 64, "rx": 0, "ry": 960},
                {"p": "2", "cls": "obj", "x": 24, "y": 82, "w": 400, "h": 860, "rx": 24, "ry": 82},
            ],
        }],
        "nodes_used": 3,
    }
    audit = geo.audit_geometry(synthetic, CANVAS_W, CANVAS_H, CANVAS_W, CANVAS_H)
    assert audit["ok"] and audit["screen_kind"] == "drawer", audit
    app._last_dump = synthetic
    app._last_audit = audit
    app._node_by_path = {n.path: n for n in audit["nodes"]}
    app._populate_tree()
    ppm = b"P6\n160 128\n255\n" + (b"\x18\x48\x68" * (160 * 128))
    app._last_frame_ppm = ppm
    app._screen_photo = tk.PhotoImage(data=ppm)
    app._last_frame_dims = (app._screen_photo.width(), app._screen_photo.height())
    app._redraw_canvas()
    assert len(app._hit_boxes) > 0

    # 4. 验证核心 BS7535 请求在无实机连接时的解析、业务状态变更与日志详情渲染
    app.model.auto_reply = False
    for msg_name in (
        "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA",
        "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA",
        "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA",
        "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA",
    ):
        mid = link.find_msg(msg_name, exact=True)
        app.model.handle_tx_frame(mid, link.ipc_frame(mid, b""))

    mid_nuc = link.find_msg("MSG_4_REQ_RES_INFRARED_SD_NUC", exact=True)
    app.model.handle_tx_frame(
        mid_nuc, link.ipc_frame(mid_nuc, link.pack_struct("UiRequestInfraredSdNuc", {"operationType": 1}, header=False))
    )
    assert app.model.state["nuc_op"] == 1

    mid_sle = link.find_msg("MSG_4_REQ_RES_STAR_FLASH_SWITCH", exact=True)
    app.model.handle_tx_frame(
        mid_sle, link.ipc_frame(mid_sle, link.pack_struct("UiRequestAdjustStarFlashSwitch", {"sw": 1}, header=False))
    )
    assert app.model.state["sle_sw"] == 1

    mid_luma = link.find_msg("MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA", exact=True)
    app.model.handle_tx_frame(
        mid_luma, link.ipc_frame(mid_luma, link.pack_struct("UiRequestWeaponSetReticleBrightness", {"brightness": 85}, header=False))
    )
    assert app.model.reticle["manual_luma"] == 85

    mid_del = link.find_msg("MSG_4_REQ_RES_DEL_MEDIA_FILE", exact=True)
    app.model.handle_tx_frame(mid_del, link.ipc_frame(mid_del, b"\x0bmock_01.mp4\x00"))
    mid_mark = link.find_msg("MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG", exact=True)
    app.model.handle_tx_frame(
        mid_mark,
        link.ipc_frame(mid_mark, link.pack_struct("UiRequestWeaponMarkConfigOperate",
                                                  {"videoChannel": 0, "weaponIndex": 2, "opType": 1}, header=False)),
    )
    assert app.model.reticle["cur_weapon"] == 2
    mid_pos = link.find_msg("MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION", exact=True)
    app.model.handle_tx_frame(
        mid_pos,
        link.ipc_frame(mid_pos, link.pack_struct("UiRequestWeaponSetShootPosition",
                                                 {"videoChannel": 0, "weaponIndex": 2, "distanceIndex": 1, "moveDir": 4},
                                                 header=False)),
    )
    assert app.model.reticle["weapons"][1]["items"][0]["rel_x"] == 2
    app.model.reset_reticle_profiles()
    app.model.auto_reply = True

    rx_iids = []
    while not app._log_queue.empty():
        entry = app._log_queue.get_nowait()
        idx = len(app._log_entries)
        app._log_entries.append(entry)
        iid = str(idx)
        app.log_tree.insert("", tk.END, values=(entry["time"], entry["direction"], entry["summary"]),
                            tags=(entry["direction"],), iid=iid)
        if entry["direction"] == "RX<-UI":
            rx_iids.append(iid)
    assert len(rx_iids) == 10, rx_iids
    app.log_tree.selection_set(rx_iids[7])
    app._on_log_select(None)
    txt = app.txt_log_detail.get("1.0", tk.END).strip()
    assert "MSG_4_REQ_RES_DEL_MEDIA_FILE" in txt and "mock_01.mp4" in txt, txt

    # 5. 验证罗盘 24 点自动校准、手动去坏点计数、通用/媒体配置保存与今日多类型媒体库
    lib = host_model.make_bs7535_media_library()
    types = {m["type"] for m in lib}
    assert types == {0, 1, 2}, types
    today_dt = host_model.datetime.date.today()
    assert any(host_model.datetime.datetime.fromtimestamp(m["createTime"]).date() == today_dt for m in lib)

    app.model.auto_reply = False
    mid_cal = link.find_msg("MSG_4_REQ_RES_COMPASS_START_CALIBRATION", exact=True)
    app.model.handle_tx_frame(mid_cal, link.ipc_frame(
        mid_cal, link.pack_struct("UiRequestStartCompassCalibration", {"method": 0, "number": 24}, header=False)))
    assert app.model.calib_sim["active"] and app.model.calib_sim["total"] == 24
    mid_stop = link.find_msg("MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION", exact=True)
    app.model.handle_tx_frame(mid_stop, link.ipc_frame(
        mid_stop, link.pack_struct("UiRequestStopCompassCalibration", {"saveFlag": 1}, header=False)))
    assert not app.model.calib_sim["active"]

    bp_before = app.model.state["bad_pixel_count"]
    mid_bp = link.find_msg("MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL", exact=True)
    app.model.handle_tx_frame(mid_bp, link.ipc_frame(
        mid_bp, link.pack_struct("UiRequestInfraredManualRemoveBadPixel",
                                 {"operationType": 3, "functionOperation": 1, "cursorOperation": 0, "badPixelOperation": 1},
                                 header=False)))
    assert app.model.state["bad_pixel_count"] == bp_before + 1

    mid_cc = link.find_msg("MSG_4_REQ_RES_SET_USER_COMMON_CONFIG", exact=True)
    app.model.handle_tx_frame(mid_cc, link.ipc_frame(
        mid_cc, link.pack_struct("UiRequestSetUserCommonConfig",
                                 {"saveFlag": 1, "showDateTime": 0, "standbyTimeout": 600, "shutdownTimeout": 900,
                                  "distanceUnit": 1, "batteryLevel": -1}, header=False)))
    assert app.model.state["shutdown_timeout"] == 900 and app.model.state["distance_unit"] == 1

    mid_mc = link.find_msg("MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG", exact=True)
    app.model.handle_tx_frame(mid_mc, link.ipc_frame(
        mid_mc, link.pack_struct("UiRequestSetUserMediaConfig",
                                 {"saveFlag": 1, "burstCount": 3, "maxRecordDuration": 600,
                                  "recoilPreRecordSwitch": 1, "recoilPreRecordDuration": 15, "micSwitch": 1}, header=False)))
    assert app.model.state["burst_count"] == 3 and app.model.state["mic_sw"] == 1
    app.model.auto_reply = True

    root.update_idletasks()
    root.destroy()
    print("[PASS] bs7535_host gui selftest: Tk UI, %d notifications, %d requests, %d responses, geo audit OK." % (
        len(host_model.BS7535_SUBSCRIBED_NOTIFICATIONS),
        len(host_model.BS7535_OUTBOUND_REQUESTS),
        len(host_model.BS7535_SUBSCRIBED_RESPONSES),
    ))
    return 0


def main():
    parser = argparse.ArgumentParser(description="BS7535 9341 host simulator GUI")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--port", type=int, default=29342)
    parser.add_argument("--auto-start", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args()
    if args.selftest:
        return run_selftest()
    root = tk.Tk()
    BsHostSimulatorApp(root, exe_path=args.exe, auto_start=args.auto_start, port=args.port)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
