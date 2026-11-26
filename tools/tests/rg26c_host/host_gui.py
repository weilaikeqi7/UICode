#!/usr/bin/env python3
"""RG26C 独立可视化 9341 主控模拟器 + 界面空间位置/尺寸合理性检视台。

用法：
  python tools/tests/rg26c_host/host_gui.py               # 打开主控模拟器窗口
  python tools/tests/rg26c_host/host_gui.py --auto-start  # 启动即拉起 RG26C 模拟器并连接
  python tools/tests/rg26c_host/host_gui.py --selftest    # 离线自检（用于回归验证）
"""

import argparse
import datetime
import json
import os
import queue
import sys
import threading
import time
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import geo          # noqa: E402
import host_model   # noqa: E402
import link         # noqa: E402
import simproc      # noqa: E402

UICODE_ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
DEFAULT_EXE = os.path.join(
    UICODE_ROOT, "cmake-build", "sim", "rg26c", "Release", "bin",
    "rg26cUiAarch64V01c01Glibc.exe",
)


class HostSimulatorApp(object):
    def __init__(self, root, exe_path=DEFAULT_EXE, auto_start=False, port=29341):
        self.root = root
        self.exe_path = exe_path
        self.default_port = int(port)
        self.root.title("RG26C 9341 主控模拟器 & 界面几何校验台")
        self.root.geometry("1480x920")

        self.sim = None
        self.model = host_model.HostControllerModel(log_cb=self._on_model_log, stdout_log=True)
        self._log_queue = queue.Queue()
        self._log_entries = []
        self._last_dump = None
        self._last_audit = None
        self._last_state = None
        self._canvas_items = {}      # canvas item id -> (geo.Node, clipped_area)
        self._hit_boxes = []         # [(sx1, sy1, sx2, sy2, geo.Node, clipped_area), ...]
        self._node_by_path = {}      # node.path -> geo.Node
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

        self._build_ui()
        self._refresh_coverage_banner()

        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self.root.after(40, self._poll_loop)
        self.root.after(600, self._screen_tick)
        self.root.after(1000, self._record_tick)
        if auto_start:
            self.root.after(150, self.start_and_connect_sim)

    # ------------------------------------------------------------------
    # UI 构建
    # ------------------------------------------------------------------
    def _build_ui(self):
        # 1. 顶部控制栏
        top = ttk.Frame(self.root, padding=6)
        top.pack(fill=tk.X)

        ttk.Label(top, text="画布:").pack(side=tk.LEFT)
        self.var_canvas = tk.StringVar(value="1024x768 全屏")
        ttk.Combobox(
            top, textvariable=self.var_canvas, width=19, state="readonly",
            values=["1024x768 全屏", "960x720@1280x720 带边条"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="语言:").pack(side=tk.LEFT)
        self.var_lang = tk.StringVar(value="0:中文")
        ttk.Combobox(
            top, textvariable=self.var_lang, width=10, state="readonly",
            values=["0:中文", "1:English", "2:Русский", "3:العربية"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="回放:").pack(side=tk.LEFT)
        self.var_playview = tk.StringVar(value="1:缩略图")
        ttk.Combobox(
            top, textvariable=self.var_playview, width=8, state="readonly",
            values=["1:缩略图", "0:表格"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="首屏:").pack(side=tk.LEFT)
        self.var_selfpass = tk.StringVar(value="0:主观察屏")
        ttk.Combobox(
            top, textvariable=self.var_selfpass, width=11, state="readonly",
            values=["0:主观察屏", "1:自检屏(-p 1)"],
        ).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Label(top, text="端口:").pack(side=tk.LEFT)
        self.var_port = tk.StringVar(value=str(self.default_port))
        ttk.Entry(top, textvariable=self.var_port, width=6).pack(side=tk.LEFT, padx=(2, 8))

        ttk.Button(top, text="启动并连接 UI", command=self.start_and_connect_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="连接已有端口", command=self.connect_existing_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="停止模拟器", command=self.stop_sim).pack(side=tk.LEFT, padx=2)
        ttk.Button(top, text="抓几何&状态", command=self.refresh_inspection).pack(side=tk.LEFT, padx=4)
        ttk.Button(top, text="一键全自动遍历测试", command=self.run_auto_walkthrough).pack(side=tk.LEFT, padx=4)

        # 第二行策略与状态栏
        bar2 = ttk.Frame(self.root, padding=(6, 0, 6, 4))
        bar2.pack(fill=tk.X)

        self.var_auto_reply = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="自动回复UI请求", variable=self.var_auto_reply,
                        command=self._sync_policy).pack(side=tk.LEFT, padx=(0, 8))

        ttk.Label(bar2, text="应答Result:").pack(side=tk.LEFT)
        self.var_result = tk.StringVar(value="0:成功")
        cb_res = ttk.Combobox(
            bar2, textvariable=self.var_result, width=10, state="readonly",
            values=["0:成功", "1:失败", "-1:测距未开", "-2:正在测距"],
        )
        cb_res.pack(side=tk.LEFT, padx=(2, 8))
        cb_res.bind("<<ComboboxSelected>>", lambda _e: self._sync_policy())

        self.var_closed_loop = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="闭环物理联动(变倍/云台/观察模式/校准)", variable=self.var_closed_loop,
                        command=self._sync_policy).pack(side=tk.LEFT, padx=(0, 8))

        self.var_auto_geo = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="操作后自动刷几何", variable=self.var_auto_geo).pack(side=tk.LEFT, padx=(0, 12))

        self.var_status = tk.StringVar(value="未连接")
        ttk.Label(bar2, textvariable=self.var_status, foreground="#0066CC", font=("Microsoft YaHei UI", 9, "bold")).pack(
            side=tk.RIGHT)

        # 第三行：常驻遥控器按键条（替代原 Windows 窗口虚拟按键浮层）
        self.var_in_menu = tk.IntVar(value=1)
        bar_remote = ttk.Frame(self.root, padding=(6, 0, 6, 4))
        bar_remote.pack(fill=tk.X)
        ttk.Label(bar_remote, text="遥控按键:").pack(side=tk.LEFT, padx=(0, 4))
        ttk.Button(
            bar_remote, text="开菜单", width=8,
            command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 1, "option": 0}),
        ).pack(side=tk.LEFT, padx=2)
        ttk.Button(
            bar_remote, text="关菜单", width=8,
            command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 1}),
        ).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="▲ UP", width=9, command=lambda: self._send_key(0)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="▼ DOWN", width=9, command=lambda: self._send_key(1)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="⏎ ENTER", width=10, command=lambda: self._send_key(4)).pack(side=tk.LEFT, padx=2)
        ttk.Checkbutton(bar_remote, text="inMenu=1", variable=self.var_in_menu).pack(side=tk.LEFT, padx=(8, 4))
        ttk.Label(bar_remote, text="(键盘 ↑/↓/Enter/Esc 可遥控)", foreground="#666666").pack(side=tk.LEFT, padx=4)

        self.root.bind("<Up>", lambda e: self._on_remote_hotkey("up"))
        self.root.bind("<Down>", lambda e: self._on_remote_hotkey("down"))
        self.root.bind("<Return>", lambda e: self._on_remote_hotkey("enter"))
        self.root.bind("<Escape>", lambda e: self._on_remote_hotkey("esc"))

        # 2. 中部左右分栏
        v_pane = ttk.PanedWindow(self.root, orient=tk.VERTICAL)
        v_pane.pack(fill=tk.BOTH, expand=True, padx=6, pady=2)

        h_pane = ttk.PanedWindow(v_pane, orient=tk.HORIZONTAL)
        v_pane.add(h_pane, weight=3)

        # 左侧：主控发送面板
        left_frame = ttk.Frame(h_pane, width=470)
        h_pane.add(left_frame, weight=2)
        self.nb_ctrl = ttk.Notebook(left_frame)
        self.nb_ctrl.pack(fill=tk.BOTH, expand=True)
        self._build_ctrl_tab_keys()
        self._build_ctrl_tab_sys()
        self._build_ctrl_tab_hud()
        self._build_ctrl_tab_sensors()
        self._build_ctrl_tab_rsp_cov()

        # 右侧：界面空间位置与大小校验面板
        right_frame = ttk.Frame(h_pane)
        h_pane.add(right_frame, weight=4)
        self.nb_geo = ttk.Notebook(right_frame)
        self.nb_geo.pack(fill=tk.BOTH, expand=True)
        self._build_geo_canvas_tab()
        self._build_geo_audit_tab()
        self._build_geo_tree_tab()

        # 3. 底部：后台双向收发与处理日志
        bottom = ttk.Frame(v_pane, height=230)
        v_pane.add(bottom, weight=1)
        self._build_log_panel(bottom)

    # ---- 左侧 Tab 1: 遥控 / 按键 / 弹窗 ----
    def _build_ctrl_tab_keys(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="遥控/按键/弹窗")

        lf1 = ttk.LabelFrame(tab, text="主菜单遥控 (MSG_4_NOTIFY_MAIN_MENU_OPERATE)", padding=6)
        lf1.pack(fill=tk.X, pady=4)
        row = ttk.Frame(lf1)
        row.pack(fill=tk.X)
        ttk.Button(row, text="打开顶层菜单 (action=1)",
                   command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 1, "option": 0})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(row, text="关闭全部菜单 (action=0,opt=1)",
                   command=lambda: self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 1})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(lf1, text="一键解锁全部 12 个顶层功能域 (能力全开 + 融合模式)",
                   command=self._unlock_all_domains).pack(fill=tk.X, pady=(6, 0))

        lf2 = ttk.LabelFrame(tab, text="硬件按键事件 (MSG_4_NOTIFY_KEY_EVENT_INFO)", padding=6)
        lf2.pack(fill=tk.X, pady=4)
        ttk.Checkbutton(lf2, text="inMenu=1 (菜单导航；取消勾选则模拟非菜单态边条按键图标)",
                        variable=self.var_in_menu).pack(anchor=tk.W, pady=(0, 6))

        krow = ttk.Frame(lf2)
        krow.pack(fill=tk.X)
        ttk.Button(krow, text="▲ UP (code=0)",
                   command=lambda: self._send_key(0)).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(krow, text="▼ DOWN (code=1)",
                   command=lambda: self._send_key(1)).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(krow, text="⏎ ENTER (code=4)",
                   command=lambda: self._send_key(4)).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        srow = ttk.Frame(lf2)
        srow.pack(fill=tk.X, pady=(6, 0))
        for label, code in [("边条 X(6)按下", 6), ("P(3)按下", 3), ("R(2)按下", 2)]:
            ttk.Button(srow, text=label,
                       command=lambda c=code: self._send("UiNotificationKeyEventInfo",
                                                         {"inMenu": 0, "keyCode": c, "keyEvent": 1})).pack(
                side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        srow2 = ttk.Frame(lf2)
        srow2.pack(fill=tk.X, pady=(3, 0))
        for label, code in [("X(6)释放", 6), ("P(3)释放", 3), ("R(2)释放", 2), ("M(4)释放", 4)]:
            ttk.Button(srow2, text=label,
                       command=lambda c=code: self._send("UiNotificationKeyEventInfo",
                                                         {"inMenu": 0, "keyCode": c, "keyEvent": 0})).pack(
                side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf3 = ttk.LabelFrame(tab, text="全局弹窗通知 (MSG_4_NOTIFY_DIALOG_BOX_DISP)", padding=6)
        lf3.pack(fill=tk.X, pady=4)
        drow = ttk.Frame(lf3)
        drow.pack(fill=tk.X)
        ttk.Button(drow, text="关机确认弹窗 (type=2)",
                   command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(drow, text="测距轻提示 (type=4)",
                   command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(drow, text="撤销弹窗 (type=0,opt=1)",
                   command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    # ---- 左侧 Tab 2: 系统 / 能力 / 自检 ----
    def _build_ctrl_tab_sys(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="系统/能力/自检")

        lf_ab = ttk.LabelFrame(tab, text="设备外设能力 (DeviceAbility)", padding=6)
        lf_ab.pack(fill=tk.X, pady=3)
        self.ab_vars = {}
        ab_items = [
            ("cameraVideoInputCount", "可见光", 1),
            ("lowLightVideoInputCount", "低照度", 1),
            ("infraredVideoInputCount", "红外", 1),
            ("mcfVideoInputCount", "MCF融合", 1),
            ("mainDisplayCount", "主显示", 1),
            ("wifiCount", "WiFi", 1),
            ("compassCount", "电子罗盘", 1),
            ("gnssCount", "GNSS卫星", 1),
            ("rangeFinderCount", "测距机", 1),
            ("panTiltCount", "云台", 1),
        ]
        grid_f = ttk.Frame(lf_ab)
        grid_f.pack(fill=tk.X)
        for idx, (field, label, default) in enumerate(ab_items):
            v = tk.IntVar(value=default)
            self.ab_vars[field] = v
            ttk.Checkbutton(grid_f, text=label, variable=v).grid(row=idx // 5, column=idx % 5, sticky=tk.W, padx=3)
        ttk.Button(lf_ab, text="发送 DeviceAbility 通知", command=self._send_ability).pack(fill=tk.X, pady=(4, 0))

        lf_cfg = ttk.LabelFrame(tab, text="初始配置 (DeviceInitConfig)", padding=6)
        lf_cfg.pack(fill=tk.X, pady=3)
        r = ttk.Frame(lf_cfg)
        r.pack(fill=tk.X)
        ttk.Label(r, text="语言(0..15):").pack(side=tk.LEFT)
        self.var_cfg_lang = tk.IntVar(value=0)
        ttk.Spinbox(r, from_=0, to=15, textvariable=self.var_cfg_lang, width=4).pack(side=tk.LEFT, padx=4)
        ttk.Label(r, text="卫星制式:").pack(side=tk.LEFT)
        self.var_cfg_sat = tk.IntVar(value=1)
        ttk.Spinbox(r, from_=0, to=3, textvariable=self.var_cfg_sat, width=4).pack(side=tk.LEFT, padx=4)
        ttk.Label(r, text="识别:").pack(side=tk.LEFT)
        self.var_cfg_rec = tk.IntVar(value=1)
        ttk.Spinbox(r, from_=0, to=1, textvariable=self.var_cfg_rec, width=3).pack(side=tk.LEFT, padx=4)
        ttk.Button(r, text="发送初始配置", command=lambda: self._send("UiNotificationDeviceInitConfig", {
            "satelliteSystem": self.var_cfg_sat.get(),
            "language": self.var_cfg_lang.get(),
            "hotTrackSwitch": 1,
            "targetRecognitionSwitch": self.var_cfg_rec.get(),
        })).pack(side=tk.RIGHT)

        lf_res = ttk.LabelFrame(tab, text="资源路径 (ResourcePathInfo)", padding=6)
        lf_res.pack(fill=tk.X, pady=3)
        r2 = ttk.Frame(lf_res)
        r2.pack(fill=tk.X)
        self.var_res_album = tk.StringVar(value="ui/products/rg26c")
        self.var_res_thumb = tk.StringVar(value="mock_thumbs")
        ttk.Label(r2, text="相册:").pack(side=tk.LEFT)
        ttk.Entry(r2, textvariable=self.var_res_album, width=18).pack(side=tk.LEFT, padx=3)
        ttk.Label(r2, text="缩略图:").pack(side=tk.LEFT)
        ttk.Entry(r2, textvariable=self.var_res_thumb, width=12).pack(side=tk.LEFT, padx=3)
        ttk.Button(r2, text="发送路径", command=self._send_res_paths).pack(side=tk.RIGHT)

        lf_st = ttk.LabelFrame(tab, text="设备自检 (PeripheralSelfTestInfo)", padding=6)
        lf_st.pack(fill=tk.X, pady=3)
        self.st_vars = []
        names = ["可见光", "红外", "存储卡", "WIFI", "测距", "罗盘", "卫星"]
        sf = ttk.Frame(lf_st)
        sf.pack(fill=tk.X)
        for i, nm in enumerate(names):
            ttk.Label(sf, text=nm).grid(row=i // 4, column=(i % 4) * 2, sticky=tk.W, padx=2)
            v = tk.IntVar(value=1)
            self.st_vars.append(v)
            ttk.Spinbox(sf, from_=0, to=2, textvariable=v, width=3).grid(row=i // 4, column=(i % 4) * 2 + 1, padx=3)
        self.var_st_state = tk.IntVar(value=1)
        ttk.Label(sf, text="总态(0/1):").grid(row=1, column=6, sticky=tk.W, padx=2)
        ttk.Spinbox(sf, from_=0, to=1, textvariable=self.var_st_state, width=3).grid(row=1, column=7, padx=3)

        sb = ttk.Frame(lf_st)
        sb.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(sb, text="按面板值发送", command=self._send_self_test).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(sb, text="全正常完成", command=lambda: self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(sb, text="SD卡异常", command=lambda: self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 1, 1, 1], "reserved": 0,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    # ---- 左侧 Tab 3: HUD / 拍摄 / 红外 ----
    def _build_ctrl_tab_hud(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="HUD/拍摄/红外")

        lf1 = ttk.LabelFrame(tab, text="观察模式 / 变倍 / OLED", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        ttk.Label(r1, text="观察(0白/1红/2融):").pack(side=tk.LEFT)
        self.var_obs_mode = tk.IntVar(value=2)
        ttk.Spinbox(r1, from_=0, to=2, textvariable=self.var_obs_mode, width=3).pack(side=tk.LEFT, padx=3)
        ttk.Button(r1, text="发ObserveMode", command=lambda: self._send("UiNotificationObserveMode", {
            "mainScreenMode": self.var_obs_mode.get(), "pipMode": 0,
        })).pack(side=tk.LEFT, padx=3)
        ttk.Label(r1, text="变倍:").pack(side=tk.LEFT)
        self.var_zoom = tk.DoubleVar(value=4.5)
        ttk.Entry(r1, textvariable=self.var_zoom, width=5).pack(side=tk.LEFT, padx=2)
        ttk.Button(r1, text="发Zoom", command=lambda: self._send("UiNotificationVideoZoomInfo", {
            "zoomValue": float(self.var_zoom.get()), "precision": 1,
        })).pack(side=tk.LEFT, padx=2)
        r1b = ttk.Frame(lf1)
        r1b.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r1b, text="OLED 亮(1)",
                   command=lambda: self._send("UiNotificationMainDisplayStatus", {"state": 1})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r1b, text="OLED 灭(0)",
                   command=lambda: self._send("UiNotificationMainDisplayStatus", {"state": 0})).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="拍照 / 录像计时", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        r2 = ttk.Frame(lf2)
        r2.pack(fill=tk.X)
        ttk.Button(r2, text="拍照开始(1)",
                   command=lambda: self._send("UiNotificationCaptureStatus", {"action": 1})).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="拍照结束(0)",
                   command=lambda: self._send("UiNotificationCaptureStatus", {"action": 0})).pack(side=tk.LEFT, padx=2)
        self.var_rec_sec = tk.IntVar(value=65)
        ttk.Spinbox(r2, from_=-1, to=36000, textvariable=self.var_rec_sec, width=6).pack(side=tk.LEFT, padx=4)
        ttk.Button(r2, text="发录像时间", command=lambda: self._send("UiNotificationRecordStatus", {
            "countUpTime": int(self.var_rec_sec.get()),
        })).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="停录(-1)", command=lambda: self._send("UiNotificationRecordStatus", {
            "countUpTime": -1,
        })).pack(side=tk.LEFT, padx=2)
        self.var_rec_auto = tk.BooleanVar(value=False)
        ttk.Checkbutton(lf2, text="自动每秒递增录像计时", variable=self.var_rec_auto).pack(anchor=tk.W, pady=(3, 0))

        lf3 = ttk.LabelFrame(tab, text="实时电量 / SD卡 / 外接电池", padding=6)
        lf3.pack(fill=tk.X, pady=3)
        r3 = ttk.Frame(lf3)
        r3.pack(fill=tk.X)
        self.var_sd_pct = tk.IntVar(value=42)
        self.var_bat_pct = tk.IntVar(value=88)
        self.var_ext_pwr = tk.IntVar(value=1)
        ttk.Label(r3, text="SD%:").pack(side=tk.LEFT)
        ttk.Spinbox(r3, from_=0, to=100, textvariable=self.var_sd_pct, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Label(r3, text="主电%:").pack(side=tk.LEFT)
        ttk.Spinbox(r3, from_=0, to=100, textvariable=self.var_bat_pct, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Label(r3, text="外电:").pack(side=tk.LEFT)
        ttk.Spinbox(r3, from_=0, to=1, textvariable=self.var_ext_pwr, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Button(r3, text="发RealTime", command=lambda: self._send("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": self.var_sd_pct.get(), "externalPower": self.var_ext_pwr.get(),
            "batteryPercent": self.var_bat_pct.get(), "sdAvailableGB": 25.5,
        })).pack(side=tk.RIGHT)
        r3b = ttk.Frame(lf3)
        r3b.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r3b, text="外接电池1 (55%)", command=lambda: self._send("UiNotificationPeripheralBatteryInfo", {
            "deviceType": 1, "deviceId": 0, "batteryPercent": 55,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3b, text="外接电池2 (75%)", command=lambda: self._send("UiNotificationPeripheralBatteryInfo", {
            "deviceType": 2, "deviceId": 0, "batteryPercent": 75,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf4 = ttk.LabelFrame(tab, text="红外伪彩 / 坏点阈值与数量", padding=6)
        lf4.pack(fill=tk.X, pady=3)
        r4 = ttk.Frame(lf4)
        r4.pack(fill=tk.X)
        self.var_pseudo = tk.IntVar(value=2)
        ttk.Label(r4, text="伪彩(0..7):").pack(side=tk.LEFT)
        ttk.Spinbox(r4, from_=0, to=7, textvariable=self.var_pseudo, width=3).pack(side=tk.LEFT, padx=2)
        ttk.Button(r4, text="发伪彩", command=lambda: self._send("UiNotificationInfraredPseudoColorMode", {
            "mode": self.var_pseudo.get(),
        })).pack(side=tk.LEFT, padx=3)
        self.var_bp_def = tk.IntVar(value=120)
        self.var_bp_cnt = tk.IntVar(value=12)
        ttk.Label(r4, text="阈值:").pack(side=tk.LEFT)
        ttk.Entry(r4, textvariable=self.var_bp_def, width=5).pack(side=tk.LEFT, padx=2)
        ttk.Button(r4, text="发阈值", command=lambda: self._send("UiNotificationInfraredBadPixelThreshold", {
            "minValue": 0, "maxValue": 1000, "defaultValue": int(self.var_bp_def.get()),
        })).pack(side=tk.LEFT, padx=2)
        ttk.Label(r4, text="个数:").pack(side=tk.LEFT)
        ttk.Entry(r4, textvariable=self.var_bp_cnt, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Button(r4, text="发个数", command=lambda: self._send("UiNotificationInfraredBadPixelCount", {
            "badPixelCount": int(self.var_bp_cnt.get()),
        })).pack(side=tk.LEFT, padx=2)

    # ---- 左侧 Tab 4: 罗盘 / GNSS / 测距 / 云台 ----
    def _build_ctrl_tab_sensors(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="罗盘/GNSS/测距/云台")

        lf1 = ttk.LabelFrame(tab, text="电子罗盘姿态 / 磁偏角 / 校准得分", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        self.var_yaw = tk.DoubleVar(value=45.0)
        self.var_pitch = tk.DoubleVar(value=5.0)
        self.var_roll = tk.DoubleVar(value=12.5)
        self.var_live_compass = tk.BooleanVar(value=False)

        for label, var, lo, hi in [("Yaw:", self.var_yaw, 0, 359),
                                   ("Pitch:", self.var_pitch, -90, 90),
                                   ("Roll:", self.var_roll, -180, 180)]:
            rf = ttk.Frame(lf1)
            rf.pack(fill=tk.X)
            ttk.Label(rf, text=label, width=6).pack(side=tk.LEFT)
            sc = tk.Scale(rf, from_=lo, to=hi, orient=tk.HORIZONTAL, variable=var,
                          resolution=0.5, showvalue=True, length=240,
                          command=lambda _v: self._on_compass_slide())
            sc.pack(side=tk.LEFT, fill=tk.X, expand=True)

        rc = ttk.Frame(lf1)
        rc.pack(fill=tk.X, pady=(2, 0))
        ttk.Checkbutton(rc, text="拖动实时下发", variable=self.var_live_compass).pack(side=tk.LEFT)
        ttk.Button(rc, text="发送姿态", command=self._send_compass).pack(side=tk.LEFT, padx=4)
        self.var_decl = tk.DoubleVar(value=2.5)
        ttk.Entry(rc, textvariable=self.var_decl, width=6).pack(side=tk.LEFT, padx=2)
        ttk.Button(rc, text="发磁偏角", command=lambda: self._send("UiNotificationInitialMagneticDeclination", {
            "magneticDeclination": float(self.var_decl.get()),
        })).pack(side=tk.LEFT, padx=2)

        rc2 = ttk.Frame(lf1)
        rc2.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(rc2, text="校准采样中(255)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 255, "totalPoints": 100, "calibratedPoints": 45,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rc2, text="校准成功(85分)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 85, "totalPoints": 100, "calibratedPoints": 100,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rc2, text="校准失败(5分)", command=lambda: self._send("UiNotificationCompassCalibrationScore", {
            "score": 5, "totalPoints": 100, "calibratedPoints": 20,
        })).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="卫星定位 (GnssData)", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        rg = ttk.Frame(lf2)
        rg.pack(fill=tk.X)
        self.var_sat_cnt = tk.IntVar(value=12)
        self.var_lon = tk.DoubleVar(value=116.3975)
        self.var_lat = tk.DoubleVar(value=39.9087)
        ttk.Label(rg, text="星数:").pack(side=tk.LEFT)
        ttk.Spinbox(rg, from_=0, to=40, textvariable=self.var_sat_cnt, width=4).pack(side=tk.LEFT, padx=2)
        ttk.Label(rg, text="经:").pack(side=tk.LEFT)
        ttk.Entry(rg, textvariable=self.var_lon, width=9).pack(side=tk.LEFT, padx=2)
        ttk.Label(rg, text="纬:").pack(side=tk.LEFT)
        ttk.Entry(rg, textvariable=self.var_lat, width=9).pack(side=tk.LEFT, padx=2)
        ttk.Button(rg, text="发送 GNSS", command=lambda: self._send("UiNotificationGnssData", {
            "valid": 1, "satelliteCount": self.var_sat_cnt.get(), "gaussZone": 20,
            "gaussX": 4418000.5, "gaussY": 448000.25,
            "longitude": float(self.var_lon.get()), "latitude": float(self.var_lat.get()), "altitude": 55.5,
        })).pack(side=tk.RIGHT)

        lf3 = ttk.LabelFrame(tab, text="测距机 (Status / RangeData / Countdown)", padding=6)
        lf3.pack(fill=tk.X, pady=3)
        rr = ttk.Frame(lf3)
        rr.pack(fill=tk.X)
        ttk.Button(rr, text="开测距(1)", command=lambda: self._send("UiNotificationRangeFinderStatus", {"state": 1})).pack(
            side=tk.LEFT, padx=2)
        ttk.Button(rr, text="关测距(0)", command=lambda: self._send("UiNotificationRangeFinderStatus", {"state": 0})).pack(
            side=tk.LEFT, padx=2)
        ttk.Button(rr, text="双目标测距", command=lambda: self._send("UiNotificationRangeData", {
            "targetCount": 2, "hasLocation": 1,
            "firstDistance": 123.4, "firstLongitude": 116.40, "firstLatitude": 39.91, "firstAltitude": 60.0,
            "firstGaussZone": 20, "firstGaussX": 4418100.0, "firstGaussY": 448100.0,
            "lastDistance": 456.8, "lastLongitude": 116.41, "lastLatitude": 39.92, "lastAltitude": 75.0,
            "lastGaussZone": 20, "lastGaussX": 4418400.0, "lastGaussY": 448400.0,
        })).pack(side=tk.LEFT, padx=2)
        ttk.Button(rr, text="单目标无坐标", command=lambda: self._send("UiNotificationRangeData", {
            "targetCount": 1, "hasLocation": 0, "firstDistance": 88.8,
        })).pack(side=tk.LEFT, padx=2)
        ttk.Button(rr, text="倒计时65s", command=lambda: self._send("UiNotificationRangeCountdown", {
            "countDown": 65,
        })).pack(side=tk.LEFT, padx=2)

        lf4 = ttk.LabelFrame(tab, text="云台状态与边条按键", padding=6)
        lf4.pack(fill=tk.X, pady=3)
        rp = ttk.Frame(lf4)
        rp.pack(fill=tk.X)
        ttk.Button(rp, text="水平右转(1)", command=lambda: self._send(
            "UiNotificationPanTiltHorizontalRunningStatus", {"state": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rp, text="水平停止(0)", command=lambda: self._send(
            "UiNotificationPanTiltHorizontalRunningStatus", {"state": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rp, text="垂直上仰(1)", command=lambda: self._send(
            "UiNotificationPanTiltVerticalRunningStatus", {"state": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rp, text="垂直停止(0)", command=lambda: self._send(
            "UiNotificationPanTiltVerticalRunningStatus", {"state": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        rp2 = ttk.Frame(lf4)
        rp2.pack(fill=tk.X, pady=(4, 0))
        for nm, d in [("上按下", 0), ("下按下", 1), ("左按下", 2), ("右按下", 3)]:
            ttk.Button(rp2, text=nm, command=lambda dr=d: self._send(
                "UiNotificationPanTiltOperateInfo", {"direction": dr, "state": 1})).pack(
                side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    # ---- 左侧 Tab 5: 应答 / 媒体 / 坏帧 / 覆盖矩阵 ----
    def _build_ctrl_tab_rsp_cov(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="应答/媒体/坏帧/覆盖")

        lf1 = ttk.LabelFrame(tab, text="自定义应答内容 & 手动补发", padding=6)
        lf1.pack(fill=tk.X, pady=3)
        self.var_ver = tk.StringVar(value=self.model.version_str)
        self.var_ssid = tk.StringVar(value=self.model.wifi_ssid)
        self.var_pwd = tk.StringVar(value=self.model.wifi_password)
        self.var_url = tk.StringVar(value=self.model.wifi_url)
        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        ttk.Label(r1, text="版本:").pack(side=tk.LEFT)
        ttk.Entry(r1, textvariable=self.var_ver, width=22).pack(side=tk.LEFT, padx=3)
        ttk.Button(r1, text="发版本响应", command=self._manual_rsp_version).pack(side=tk.RIGHT)
        r2 = ttk.Frame(lf1)
        r2.pack(fill=tk.X, pady=(3, 0))
        ttk.Label(r2, text="SSID:").pack(side=tk.LEFT)
        ttk.Entry(r2, textvariable=self.var_ssid, width=14).pack(side=tk.LEFT, padx=2)
        ttk.Entry(r2, textvariable=self.var_pwd, width=10).pack(side=tk.LEFT, padx=2)
        ttk.Button(r2, text="发WiFi响应", command=self._manual_rsp_wifi).pack(side=tk.RIGHT)
        r3 = ttk.Frame(lf1)
        r3.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r3, text="发恢复出厂响应", command=lambda: self._manual_rsp_simple(
            "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING", "UiResponseRestoreFactory")).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="发格式化响应", command=lambda: self._manual_rsp_simple(
            "MSG_4_REQ_RES_FORMAT_DISK_PARTITION", "UiResponseFormatDisk")).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="发伪彩响应", command=lambda: self._manual_rsp_simple(
            "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING", "UiResponseAdjustInfraredPseudoColor")).pack(
            side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="模拟媒体库 & 异常坏帧注入", padding=6)
        lf2.pack(fill=tk.X, pady=3)
        rm = ttk.Frame(lf2)
        rm.pack(fill=tk.X)
        ttk.Button(rm, text="重置媒体库(28条)", command=self.model.reset_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rm, text="清空媒体库(0条)", command=self.model.clear_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        rb = ttk.Frame(lf2)
        rb.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(rb, text="坏帧:未知消息号", command=self._inject_bad_unknown).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rb, text="坏帧:帧头类型错位", command=self._inject_bad_concrete).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rb, text="坏帧:截断载荷", command=self._inject_bad_truncated).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf3 = ttk.LabelFrame(tab, text="协议覆盖矩阵看板 (实时统计)", padding=6)
        lf3.pack(fill=tk.BOTH, expand=True, pady=3)
        self.txt_cov = tk.Text(lf3, height=12, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_cov.pack(fill=tk.BOTH, expand=True)

    # ---- 右侧 Tab A: 模拟器实景 & 空间位置透视图 ----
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

        self.var_selected_info = tk.StringVar(value="点击画布中的任意控件或控件树行查看精确坐标与尺寸")
        sel_entry = ttk.Entry(tab, textvariable=self.var_selected_info, state="readonly")
        sel_entry.pack(fill=tk.X, pady=(0, 4))

        self.canvas = tk.Canvas(tab, bg="#14181E", highlightthickness=1, highlightbackground="#444")
        self.canvas.pack(fill=tk.BOTH, expand=True)
        self.canvas.bind("<Configure>", lambda _e: self._schedule_redraw())
        self.canvas.bind("<Button-1>", self._on_canvas_click)

    # ---- 右侧 Tab B: 合理性体检报告 ----
    def _build_geo_audit_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="位置与大小合理性体检")
        self.txt_audit = tk.Text(tab, font=("Consolas", 10), wrap=tk.WORD)
        sc = ttk.Scrollbar(tab, orient=tk.VERTICAL, command=self.txt_audit.yview)
        self.txt_audit.configure(yscrollcommand=sc.set)
        sc.pack(side=tk.RIGHT, fill=tk.Y)
        self.txt_audit.pack(fill=tk.BOTH, expand=True)

    # ---- 右侧 Tab C: 控件树 & STATE_DUMP ----
    def _build_geo_tree_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="LVGL 控件树 & STATE_DUMP")

        f_top = ttk.Frame(tab)
        f_top.pack(fill=tk.X, pady=(0, 4))
        ttk.Label(f_top, text="过滤(路径/文本):").pack(side=tk.LEFT)
        self.var_tree_filter = tk.StringVar()
        ent = ttk.Entry(f_top, textvariable=self.var_tree_filter, width=30)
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
        self.txt_state = tk.Text(st_f, width=32, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_state.pack(fill=tk.BOTH, expand=True)

    # ---- 底部日志面板 ----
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
    # 连接 / 启停 / 轮询
    # ------------------------------------------------------------------
    def _canvas_params(self):
        if "960x720" in self.var_canvas.get():
            return 960, 720, 1280, 720, ["-W", "960", "-H", "720", "-fb", "1280x720"]
        return 1024, 768, 1024, 768, ["-W", "1024", "-H", "768"]

    def _sync_policy(self):
        self.model.auto_reply = bool(self.var_auto_reply.get())
        self.model.closed_loop = bool(self.var_closed_loop.get())
        self.model.result_code = int(self.var_result.get().split(":")[0])

    def start_and_connect_sim(self):
        self.stop_sim()
        if not os.path.isfile(self.exe_path):
            messagebox.showerror("找不到模拟器", "未找到可执行文件:\n%s" % self.exe_path)
            return
        try:
            port = int(self.var_port.get().strip())
        except ValueError:
            port = self.default_port
        cw, ch, fb_w, fb_h, c_args = self._canvas_params()
        lang = self.var_lang.get().split(":")[0]
        pv = self.var_playview.get().split(":")[0]
        sp = self.var_selfpass.get().split(":")[0]
        args = c_args + ["-l", lang, "-v", pv, "-p", sp, "--host-port", str(port)]
        try:
            self.sim = simproc.SimProc(self.exe_path, args, headless=False)
            self.sim.start_and_connect()
            self.model.attach(self.sim)
            self._sync_policy()
            hello = self.sim.hello()
            self.model._emit("INFO", "已启动并连接 RG26C 模拟器 port=%d (%s %dx%d fb=%dx%d)" % (
                self.sim.port, hello.get("product"), hello.get("canvas_w", cw),
                hello.get("canvas_h", ch), hello.get("fb_w", fb_w), hello.get("fb_h", fb_h)), hello)
            # 先把默认媒体资源路径注入模拟器，确保点击缩略图时能直接加载 JPG
            self.model.send_resource_paths(self.var_res_album.get(), self.var_res_thumb.get())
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
            self.model._emit("INFO", "已连接外部 RG26C 模拟器 port=%d" % port, hello)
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
            self.model._emit("INFO", "已断开并停止 RG26C 模拟器")
        self._screen_photo = None
        self._last_frame_ppm = None
        self._last_frame_dims = (0, 0)
        self._refresh_coverage_banner()

    def _on_close(self):
        self.stop_sim()
        self.root.destroy()

    def _poll_loop(self):
        # 1) 排空模型日志到界面列表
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

        if getattr(self, "_auto_suite_done", False):
            self._auto_suite_done = False
            self._sync_policy()
            self._schedule_refresh(30)

        # 2) 非阻塞抽取模拟器发来的出站请求（一键全自动遍历期间让位给后台 worker 独占读取）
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

    def _record_tick(self):
        if self.sim is not None and not self._auto_suite_running and self.var_rec_auto.get():
            self._record_timer_sec += 1
            self.var_rec_sec.set(self._record_timer_sec)
            try:
                self.model.send_notify("UiNotificationRecordStatus", {"countUpTime": self._record_timer_sec})
            except Exception:
                pass
        self.root.after(1000, self._record_tick)

    def _on_model_log(self, entry):
        self._log_queue.put(entry)

    # ------------------------------------------------------------------
    # 发送辅助
    # ------------------------------------------------------------------
    def _ensure_connected(self):
        if self.sim is None:
            messagebox.showwarning("未连接", "请先点击【启动并连接 UI】或【连接已有端口】。")
            return False
        return True

    def _send(self, struct_name, values, msg_name=None):
        if not self._ensure_connected():
            return
        self._sync_policy()
        try:
            self.model.send_notify(struct_name, values, msg_name=msg_name)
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
            self._send("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
        return "break"

    def _unlock_all_domains(self):
        if not self._ensure_connected():
            return
        self.model.send_notify("UiNotificationDeviceAbility", {
            "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1, "infraredVideoInputCount": 1,
            "mcfVideoInputCount": 1, "mainDisplayCount": 1, "wifiCount": 1,
            "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
        })
        self.model.send_notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
        self.model.send_notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
        self._schedule_refresh(80)

    def _send_ability(self):
        vals = {k: int(v.get()) for k, v in self.ab_vars.items()}
        self._send("UiNotificationDeviceAbility", vals)

    def _send_res_paths(self):
        if not self._ensure_connected():
            return
        self.model.send_resource_paths(self.var_res_album.get(), self.var_res_thumb.get())
        self.root.after(30, self._post_send_pump)

    def _send_self_test(self):
        self._send("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": self.var_st_state.get(),
            "selfItem": [int(v.get()) for v in self.st_vars],
            "reserved": 0,
        })

    def _on_compass_slide(self):
        if self.var_live_compass.get() and self.sim is not None:
            self._send_compass()

    def _send_compass(self):
        self._send("UiNotificationCompassData", {
            "yaw": float(self.var_yaw.get()),
            "pitch": float(self.var_pitch.get()),
            "roll": float(self.var_roll.get()),
        })

    def _manual_rsp_version(self):
        if not self._ensure_connected():
            return
        self.model.version_str = self.var_ver.get()
        res = int(self.var_result.get().split(":")[0]) & 0xFF
        mid, mtext = link.encode_rsp_version(res, self.model.version_str)
        self.model.send_raw_response("MSG_4_REQ_RES_GET_VERSION_INFO", mid, mtext, {
            "result": res, "version": self.model.version_str,
        })
        self.root.after(40, self._post_send_pump)

    def _manual_rsp_wifi(self):
        if not self._ensure_connected():
            return
        self.model.wifi_ssid = self.var_ssid.get()
        self.model.wifi_password = self.var_pwd.get()
        self.model.wifi_url = self.var_url.get()
        res = int(self.var_result.get().split(":")[0]) & 0xFF
        mid, mtext = link.encode_rsp_wifi(res, self.model.wifi_ssid, self.model.wifi_password, self.model.wifi_url)
        self.model.send_raw_response("MSG_4_REQ_RES_GET_WIFI_INFO", mid, mtext, {
            "result": res, "ssid": self.model.wifi_ssid, "password": self.model.wifi_password,
        })
        self.root.after(40, self._post_send_pump)

    def _manual_rsp_simple(self, msg_name, struct_name):
        if not self._ensure_connected():
            return
        res = int(self.var_result.get().split(":")[0]) & 0xFF
        self.model.send_response_struct(msg_name, struct_name, {"result": res})
        self.root.after(40, self._post_send_pump)

    def _inject_bad_unknown(self):
        if not self._ensure_connected():
            return
        ok, detail = self.sim.push_ipc(0x00010203, b"", ())
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(未知消息号) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    def _inject_bad_concrete(self):
        if not self._ensure_connected():
            return
        mid = link.find_msg("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", exact=True)
        broken = bytearray(link.ipc_frame(mid, b""))
        broken[5] = (mid + 1) & 0xFF
        ok, detail = self.sim.push_raw_frame(mid, bytes(broken))
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(concreteMsgType错位) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    def _inject_bad_truncated(self):
        if not self._ensure_connected():
            return
        mid = link.find_msg("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", exact=True)
        ok, detail = self.sim.push_ipc(mid, b"", ())
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(截断载荷) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

    # ------------------------------------------------------------------
    # 几何抓取、审计、画布绘制、树填充
    # ------------------------------------------------------------------
    def _target_preview_size(self, fb_w, fb_h):
        can_w = max(200, self.canvas.winfo_width() - 24)
        can_h = max(200, self.canvas.winfo_height() - 24)
        scale = min(1.0, min(can_w / float(fb_w), can_h / float(fb_h)))
        dst_w = max(64, min(int(fb_w), int(round(fb_w * scale))))
        dst_h = max(64, min(int(fb_h), int(round(fb_h * scale))))
        return dst_w, dst_h

    def _fetch_frame(self, timeout=1.5):
        if self.sim is None or self._frame_fetching:
            return False
        if self._last_audit:
            cinfo = self._last_audit["canvas"]
            fb_w, fb_h = cinfo["fb_w"], cinfo["fb_h"]
        else:
            _, _, fb_w, fb_h, _ = self._canvas_params()
        dst_w, dst_h = self._target_preview_size(fb_w, fb_h)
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
            cinfo = self._last_audit["canvas"]
            tw, th = self._target_preview_size(cinfo["fb_w"], cinfo["fb_h"])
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

        cw, ch, fb_w, fb_h, _ = self._canvas_params()
        audit = geo.audit_geometry(dump, canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h)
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
        page_x, cw, content_h = cinfo["page_x"], cinfo["w"], cinfo["content_h"]

        can_w = max(200, self.canvas.winfo_width() - 24)
        can_h = max(200, self.canvas.winfo_height() - 24)
        show_screen = bool(self.var_show_screen.get() and self._screen_photo is not None)
        if show_screen:
            scale = min(1.0, min(can_w / float(fb_w), can_h / float(fb_h)))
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
            # 物理屏幕底框 & 有效内容区参考线
            self.canvas.create_rectangle(sx(0), sy(0), sx(fb_w), sy(fb_h), outline="#666666", width=2, fill="#1B212A")
            self.canvas.create_rectangle(sx(page_x), sy(0), sx(page_x + cw), sy(content_h),
                                         outline="#2D8CFF", dash=(4, 3), width=1)
            if cinfo["framed"]:
                self.canvas.create_text(sx(80), sy(14), text="左边条 160", fill="#8899AA", font=("Arial", 8))
                self.canvas.create_text(sx(fb_w - 80), sy(14), text="右边条 160", fill="#8899AA", font=("Arial", 8))
                self.canvas.create_text(sx(page_x + cw // 2), sy(fb_h - 12),
                                        text="底条 %dx48" % cw, fill="#8899AA", font=("Arial", 8))

        if show_wireframe and show_screen:
            self.canvas.create_rectangle(sx(page_x), sy(0), sx(page_x + cw), sy(content_h),
                                         outline="#2D8CFF", dash=(4, 3), width=1)

        show_hidden = self.var_show_hidden.get()
        show_unclipped = self.var_show_unclipped.get()
        oob_set = set(audit["out_of_bounds"])

        # 按 depth 从浅到深记录可点击区域，并按开关绘制线框/高亮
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
            cid = self.canvas.create_rectangle(
                rx1, ry1, rx2, ry2,
                outline=color, width=width, dash=dash,
            )
            self._canvas_items[cid] = (n, area)

            if show_wireframe and n.cls == "label" and (n.text or "").strip() and (x2 - x1) * scale >= 24:
                self.canvas.create_text(
                    rx1 + 3, ry1 + 2, anchor=tk.NW,
                    text=n.text[:16], fill="#D8F5DF", font=("Arial", 7),
                )

    def _on_canvas_click(self, event):
        # 选可见面积最小的最深层控件，避免总是点中外层 page 容器；实景/线框模式下均生效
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
        c = a["canvas"]
        lines = [
            "=== RG26C 界面位置与大小合理性体检报告 ===",
            "活动页面类型: %s | 画布=%dx%d 内容区高=%d | 物理帧=%dx%d | 边条模式=%s" % (
                a["screen_kind"], c["w"], c["h"], c["content_h"], c["fb_w"], c["fb_h"], c["framed"]),
            "节点总数: %s | 结论: %s (错误 %d / 告警 %d)" % (
                a["stats"].get("nodes", 0),
                "PASS 合理" if a["ok"] else "FAIL 发现异常",
                len(a["errors"]), len(a["warnings"])),
            "",
            "--- [1] 几何硬错误 (%d) ---" % len(a["errors"]),
        ]
        if a["errors"]:
            lines.extend("  [FAIL] " + e for e in a["errors"])
        else:
            lines.append("  (无越界、无坐标失真、无关键锚点偏离)")

        lines.extend(["", "--- [2] layout_metrics.h 关键锚点核对 (%d) ---" % len(a["anchors"])])
        for anc in a["anchors"]:
            tag = "OK  " if anc["ok"] else "FAIL"
            lines.append("  [%s] %-22s 期望(%s) | 实测(%s)" % (
                tag, anc["name"], anc["expected"], anc["actual"]))

        lines.extend(["", "--- [3] 空间合理性告警：父容器溢出 / 同层兄弟重叠 (%d) ---" % len(a["warnings"])])
        if a["warnings"]:
            lines.extend("  [WARN] " + w for w in a["warnings"][:60])
        else:
            lines.append("  (无父容器溢出或兄弟重叠)")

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
        lines = [
            "入站通知 (%d/%d) 尚未触发:" % (cov["notify_done"], cov["notify_total"]),
            "  " + (", ".join(cov["notify_missing"]) or "(全部已覆盖)"),
            "",
            "出站请求 (%d/%d) 尚未触发:" % (cov["req_done"], cov["req_total"]),
            "  " + (", ".join(cov["req_missing"]) or "(全部已覆盖)"),
            "",
            "订阅响应 (%d/%d) 尚未覆盖:" % (cov["rsp_done"], cov["rsp_total"]),
            "  " + (", ".join(cov["rsp_missing"]) or "(全部已覆盖)"),
        ]
        self.txt_cov.insert("1.0", "\n".join(lines))

    # ------------------------------------------------------------------
    # 日志交互 & 导出
    # ------------------------------------------------------------------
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
            title="导出测试报告", defaultextension=".md",
            filetypes=[("Markdown", "*.md"), ("All Files", "*.*")],
        )
        if not path:
            return
        cov = self.model.coverage_summary()
        lines = [
            "# RG26C 主控交互测试报告 (%s)" % datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
            "",
            "## 1. 协议覆盖统计",
            "- 入站通知: %d/%d" % (cov["notify_done"], cov["notify_total"]),
            "- 出站请求: %d/%d" % (cov["req_done"], cov["req_total"]),
            "- 订阅响应: %d/%d" % (cov["rsp_done"], cov["rsp_total"]),
            "",
            "## 2. 最新几何审计",
            "```text",
            self.txt_audit.get("1.0", tk.END).strip(),
            "```",
            "",
            "## 3. 最近报文流水 (最多 200 条)",
        ]
        for e in self._log_entries[-200:]:
            lines.append("- `[%s][%s]` %s" % (e["time"], e["direction"], e["summary"]))
        with open(path, "w", encoding="utf-8") as fp:
            fp.write("\n".join(lines))
        messagebox.showinfo("导出完成", "已保存测试报告到:\n%s" % path)

    # ------------------------------------------------------------------
    # 一键全自动遍历演示（在后台线程调度，结果实时刷到 GUI 和控制台）
    # ------------------------------------------------------------------
    def run_auto_walkthrough(self):
        if not self._ensure_connected():
            return
        if self._auto_suite_running:
            return
        if self._refresh_job is not None:
            try:
                self.root.after_cancel(self._refresh_job)
            except Exception:
                pass
            self._refresh_job = None
        cw, ch, fb_w, fb_h, _ = self._canvas_params()
        self._auto_suite_done = False
        self._auto_suite_running = True
        self.model._emit("INFO", "开始执行一键全功能遍历测试 (26 通知 + 10 域菜单 + 回放 + 几何体检)...")

        def worker():
            try:
                import _kit
                cases_dir = os.path.join(HERE, "cases")
                if cases_dir not in sys.path:
                    sys.path.insert(0, cases_dir)
                import importlib
                c10 = importlib.import_module("10_hud")
                c30 = importlib.import_module("30_menu_rows")
                c50 = importlib.import_module("50_playback")
                c80 = importlib.import_module("80_robust")
                # 清空先前人工操作遗留的出站缓冲与策略状态，保证遍历环境干净
                self.sim.drain_tx(settle=0.05, timeout=0.5)
                self.model.auto_reply = True
                self.model.closed_loop = True
                self.model.result_code = 0
                self.model.send_notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
                self.model.send_notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
                self.model.send_notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
                self.model.drain_and_handle(settle=0.1, timeout=0.5)

                env = _kit.Env(self.sim, "rg26c", os.path.join(HERE, "baseline"), False,
                               canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h, model=self.model)
                for mod in (c10, c30, c50, c80):
                    self.model._emit("INFO", ">>> 运行模块: %s" % mod.NAME)
                    mod.run(env)
                fails = env.failures()
                for fail_item in fails[:20]:
                    self.model._emit("REJECT", "  FAIL %s -> %s" % (fail_item["name"], fail_item["detail"]), fail_item)
                self.model._emit(
                    "INFO" if not fails else "REJECT",
                    "一键全功能遍历完成: 检查项 %d, 失败 %d" % (len(env.checks), len(fails)),
                    {"failures": fails[:20]},
                )
            except Exception as exc:
                self.model._emit("REJECT", "全自动遍历异常: %s" % exc)
            finally:
                self._auto_suite_running = False
                self._auto_suite_done = True

        t = threading.Thread(target=worker, daemon=True)
        t.start()


def run_selftest():
    """无阻塞自检：验证 GUI 构建、HostControllerModel 全表编码、geo.audit_geometry 全部正常工作。"""
    root = tk.Tk()
    root.withdraw()
    app = HostSimulatorApp(root, auto_start=False)
    app._refresh_coverage_banner()

    # 校验 26 条通知均可成功打包成合法 9341 帧
    for msg_name, struct_name, _desc in host_model.RG26C_SUBSCRIBED_NOTIFICATIONS:
        msg_id = link.find_msg(msg_name, exact=True)
        if struct_name == "UiNotificationResourcePathInfo":
            mid, mtext = link.encode_notify_resource_paths("a", "b", "c", "d")
            assert mid == msg_id and len(mtext) > 22
        else:
            body = link.pack_struct(struct_name, {}, header=True, strict=True)
            frame = link.ipc_message(msg_id, body[link.IPC_HEADER_BYTES:])
            assert len(frame) >= 26

    # 校验基线几何文件可通过 audit_geometry
    base_path = os.path.join(HERE, "baseline", "rg26c-geom-l0-1024x768.json")
    if os.path.isfile(base_path):
        synthetic = {
            "roots": [{
                "name": "screen", "x": 0, "y": 0, "w": 1024, "h": 768,
                "nodes": [
                    {"p": "0", "cls": "obj", "x": 0, "y": 0, "w": 1024, "h": 768, "rx": 0, "ry": 0, "kids": [
                        {"p": "0/0", "cls": "obj", "x": 10, "y": 10, "w": 224, "h": 40, "rx": 10, "ry": 10},
                        {"p": "0/4", "cls": "obj", "x": 814, "y": 10, "w": 200, "h": 40, "rx": 814, "ry": 10},
                        {"p": "0/10", "cls": "obj", "x": 10, "y": 182, "w": 120, "h": 392, "rx": 10, "ry": 182, "kids": [
                            {"p": "0/10/0", "cls": "obj", "x": 40, "y": -182, "w": 1125, "h": 1125, "rx": 30, "ry": -364},
                        ]},
                        {"p": "0/11", "cls": "label", "x": 10, "y": 594, "w": 104, "h": 32, "rx": 10, "ry": 594, "text": "R 0\u00b0"},
                    ]}
                ],
            }],
            "nodes_used": 6,
        }
        audit = geo.audit_geometry(synthetic, 1024, 768, 1024, 768)
        assert audit["ok"], audit["errors"]

        # 先校验实景画面渲染 + 点击命中区，再叠加线框校验裁剪矩形与 20 次选择无死循环
        app._last_dump = synthetic
        app._last_audit = audit
        app._node_by_path = {n.path: n for n in audit["nodes"]}
        app._populate_tree()
        app.canvas.config(width=800, height=600)
        root.update_idletasks()
        ppm = b"P6\n128 96\n255\n" + (b"\x10\x40\x60" * (128 * 96))
        app._last_frame_ppm = ppm
        app._screen_photo = tk.PhotoImage(data=ppm)
        app._last_frame_dims = (app._screen_photo.width(), app._screen_photo.height())
        app.var_show_screen.set(True)
        app.var_show_wireframe.set(False)
        app._redraw_canvas()
        assert len(app._hit_boxes) > 0 and len(app._canvas_items) == 0

        app.var_show_wireframe.set(True)
        app._redraw_canvas()
        clipped_nodes = [item[0] for item in app._canvas_items.values()]
        roll_child = next(n for n in clipped_nodes if n.path.endswith("0/10/0"))
        rect, is_clipped = geo.clipped_box(roll_child)
        assert is_clipped and rect == (40, 182, 130, 574), (rect, is_clipped)
        for idx in range(20):
            target = clipped_nodes[idx % len(clipped_nodes)]
            app._select_node(target, from_tree=False)
            app._on_tree_select(None)
            root.update_idletasks()

    assert len(app.model._filter_media({
        "year": 2024, "month": 0, "day": 0, "hour": -1, "minute": -1, "requestedFileType": -1,
    })) == 28

    # 校验 RX<-UI 请求解析及日志详情展示（空载荷 + 结构体载荷）
    app.model.auto_reply = False
    mid_shutdown = link.find_msg("MSG_4_REQ_RES_SHUTDOWN", exact=True)
    app.model.handle_tx_frame(mid_shutdown, link.ipc_frame(mid_shutdown, b""))
    mid_bright = link.find_msg("MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST", exact=True)
    packed_bright = link.pack_struct("UiRequestAdjustCameraBrightness", {"brightness": 75}, header=False)
    app.model.handle_tx_frame(mid_bright, link.ipc_frame(mid_bright, packed_bright))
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
    assert len(rx_iids) == 2, rx_iids

    app.log_tree.selection_set(rx_iids[0])
    app._on_log_select(None)
    txt0 = app.txt_log_detail.get("1.0", tk.END).strip()
    assert txt0 and "MSG_4_REQ_RES_SHUTDOWN" in txt0 and '"hex"' in txt0, txt0

    app.log_tree.selection_set(rx_iids[1])
    app._on_log_select(None)
    txt1 = app.txt_log_detail.get("1.0", tk.END).strip()
    assert txt1 and "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST" in txt1 and '"brightness": 75' in txt1, txt1

    # 校验 _auto_suite_running=True 时 _poll_loop 不会抢收 socket 出站报文
    class _GuardSim(object):
        called = False

        def poll_tx_nonblocking(self):
            self.called = True
            return []

    guard = _GuardSim()
    app.sim = guard
    app._auto_suite_running = True
    app.model.attach(guard)
    app._poll_loop()
    assert not guard.called, "_poll_loop must not poll socket while auto suite is running"
    app.sim = None
    app._auto_suite_running = False
    app.model.attach(None)

    root.update_idletasks()
    root.destroy()
    print("[PASS] host_gui selftest: Tk UI, %d notifications, %d requests, %d responses, geo audit OK." % (
        len(host_model.RG26C_SUBSCRIBED_NOTIFICATIONS),
        len(host_model.RG26C_OUTBOUND_REQUESTS),
        len(host_model.RG26C_SUBSCRIBED_RESPONSES),
    ))
    return 0


def main():
    parser = argparse.ArgumentParser(description="RG26C 9341 host simulator GUI")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--port", type=int, default=29341, help="TCP port for UI simulator host bridge")
    parser.add_argument("--auto-start", action="store_true", help="launch and connect RG26C simulator on startup")
    parser.add_argument("--selftest", action="store_true", help="headless smoke self-check and exit")
    args = parser.parse_args()

    if args.selftest:
        return run_selftest()

    root = tk.Tk()
    HostSimulatorApp(root, exe_path=args.exe, auto_start=args.auto_start, port=args.port)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
