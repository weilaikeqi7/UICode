#!/usr/bin/env python3
"""ZK1756 独立可视化 9341 主控模拟器 + 实景/空间位置校验台。

用法：
  python tools/tests/zk1756_host/host_gui.py               # 打开主控模拟器窗口
  python tools/tests/zk1756_host/host_gui.py --auto-start  # 启动即拉起 ZK1756 模拟器并连接
  python tools/tests/zk1756_host/host_gui.py --selftest    # 离线自检（用于回归验证）
"""

import argparse
import datetime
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
    UICODE_ROOT, "cmake-build", "sim", "zk1756", "Release", "bin",
    "zk1756lcUiAarch64V01c01Glibc.exe",
)


class ZkHostSimulatorApp(object):
    def __init__(self, root, exe_path=DEFAULT_EXE, auto_start=False, port=29351):
        self.root = root
        self.exe_path = exe_path
        self.default_port = int(port)
        self.root.title("ZK1756 9341 主控模拟器 & 界面几何校验台")
        self.root.geometry("1460x900")

        self.sim = None
        self.model = host_model.ZkHostControllerModel(log_cb=self._on_model_log, stdout_log=True)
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

        self._build_ui()
        self._refresh_coverage_banner()

        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self.root.after(40, self._poll_loop)
        self.root.after(600, self._screen_tick)
        self.root.after(1000, self._record_tick)
        if auto_start:
            self.root.after(150, self.start_and_connect_sim)

    def _build_ui(self):
        top = ttk.Frame(self.root, padding=6)
        top.pack(fill=tk.X)

        ttk.Label(top, text="语言:").pack(side=tk.LEFT)
        self.var_lang = tk.StringVar(value="1:English")
        ttk.Combobox(
            top, textvariable=self.var_lang, width=11, state="readonly",
            values=["0:中文", "1:English", "2:Русский"],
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
            bar2, textvariable=self.var_result, width=10, state="readonly",
            values=["0:成功", "1:失败"],
        )
        cb_res.pack(side=tk.LEFT, padx=(2, 8))
        cb_res.bind("<<ComboboxSelected>>", lambda _e: self._sync_policy())
        self.var_auto_geo = tk.BooleanVar(value=True)
        ttk.Checkbutton(bar2, text="操作后自动刷画面/几何", variable=self.var_auto_geo).pack(side=tk.LEFT, padx=(0, 12))
        self.var_status = tk.StringVar(value="未连接")
        ttk.Label(bar2, textvariable=self.var_status, foreground="#0066CC",
                  font=("Microsoft YaHei UI", 9, "bold")).pack(side=tk.RIGHT)

        # 遥控条：包含 ZK1756 特有的 ESC 逐级退（action=0,opt=0）与 全关（action=0,opt=1）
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
        ttk.Button(bar_remote, text="▲ UP(下移/+1)", width=13, command=lambda: self._send_key(0)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="▼ DOWN(上移/-1)", width=15, command=lambda: self._send_key(1)).pack(side=tk.LEFT, padx=2)
        ttk.Button(bar_remote, text="⏎ ENTER", width=9, command=lambda: self._send_key(4)).pack(side=tk.LEFT, padx=2)
        ttk.Checkbutton(bar_remote, text="inMenu=1", variable=self.var_in_menu).pack(side=tk.LEFT, padx=(6, 4))

        self.root.bind("<Up>", lambda e: self._on_remote_hotkey("up"))
        self.root.bind("<Down>", lambda e: self._on_remote_hotkey("down"))
        self.root.bind("<Return>", lambda e: self._on_remote_hotkey("enter"))
        self.root.bind("<Escape>", lambda e: self._on_remote_hotkey("esc"))

        v_pane = ttk.PanedWindow(self.root, orient=tk.VERTICAL)
        v_pane.pack(fill=tk.BOTH, expand=True, padx=6, pady=2)
        h_pane = ttk.PanedWindow(v_pane, orient=tk.HORIZONTAL)
        v_pane.add(h_pane, weight=3)

        left_frame = ttk.Frame(h_pane, width=440)
        h_pane.add(left_frame, weight=2)
        self.nb_ctrl = ttk.Notebook(left_frame)
        self.nb_ctrl.pack(fill=tk.BOTH, expand=True)
        self._build_ctrl_tab_basic()
        self._build_ctrl_tab_hud()
        self._build_ctrl_tab_reticle()
        self._build_ctrl_tab_cov()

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

    def _build_ctrl_tab_basic(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="遥控/弹窗/媒体")

        lf1 = ttk.LabelFrame(tab, text="系统配置与全局弹窗", padding=6)
        lf1.pack(fill=tk.X, pady=4)
        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        ttk.Button(r1, text="切中文(0)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r1, text="切英文(1)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r1, text="切俄文(2)", command=lambda: self._send("UiNotificationDeviceInitConfig", {"language": 2})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        r2 = ttk.Frame(lf1)
        r2.pack(fill=tk.X, pady=(4, 0))
        ttk.Button(r2, text="关机确认弹窗", command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r2, text="撤销全部弹窗", command=lambda: self._send("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

        lf2 = ttk.LabelFrame(tab, text="资源路径 & 模拟媒体库", padding=6)
        lf2.pack(fill=tk.X, pady=4)
        self.var_album = tk.StringVar(value="ui/products/rg26c")
        self.var_thumb = tk.StringVar(value="mock_thumbs")
        ttk.Button(lf2, text="下发缩略图与语言路径",
                   command=lambda: self.model.send_resource_paths(album=self.var_album.get(), thumb=self.var_thumb.get()) if self._ensure_connected() else None).pack(fill=tk.X, pady=2)
        rm = ttk.Frame(lf2)
        rm.pack(fill=tk.X, pady=2)
        ttk.Button(rm, text="重置媒体库(28条)", command=self.model.reset_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(rm, text="清空媒体库(0条)", command=self.model.clear_media_library).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)

    def _build_ctrl_tab_hud(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="HUD / 姿态 / 测距 / 坏帧")

        lf1 = ttk.LabelFrame(tab, text="状态栏 / 姿态 / 测距测试推送", padding=6)
        lf1.pack(fill=tk.X, pady=4)
        ttk.Button(lf1, text="推送满格状态 (SD 32.5G / Bat 88% / 变倍 x4.5)",
                   command=self._push_hud_sample).pack(fill=tk.X, pady=2)
        ttk.Button(lf1, text="推送姿态 (Yaw=45° Pitch=3.5° Roll=-6.2°) & 测距 256.4m",
                   command=self._push_att_range_sample).pack(fill=tk.X, pady=2)

        self.var_rec_auto = tk.BooleanVar(value=False)
        ttk.Checkbutton(lf1, text="每秒自动累加录像计数", variable=self.var_rec_auto).pack(anchor=tk.W, pady=2)

        lf2 = ttk.LabelFrame(tab, text="异常坏帧注入", padding=6)
        lf2.pack(fill=tk.X, pady=4)
        ttk.Button(lf2, text="坏帧: 未知消息号 (0x00010203)", command=self._inject_bad_unknown).pack(fill=tk.X, pady=2)

    def _build_ctrl_tab_reticle(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="分划板 / 校枪模拟")

        lf1 = ttk.LabelFrame(tab, text="UiNotificationReticleOverallInfo (全局规格与开关)", padding=6)
        lf1.pack(fill=tk.X, pady=4)
        self.var_ret_guns = tk.IntVar(value=4)
        self.var_ret_styles = tk.IntVar(value=6)
        self.var_ret_colors = tk.IntVar(value=5)
        self.var_ret_vis = tk.IntVar(value=1)
        self.var_ret_rot = tk.IntVar(value=0)
        self.var_ret_bal = tk.IntVar(value=1)

        r1 = ttk.Frame(lf1)
        r1.pack(fill=tk.X)
        for lbl, var in [("枪数:", self.var_ret_guns), ("样式数:", self.var_ret_styles), ("颜色数:", self.var_ret_colors)]:
            ttk.Label(r1, text=lbl).pack(side=tk.LEFT)
            ttk.Spinbox(r1, from_=1, to=20, textvariable=var, width=4).pack(side=tk.LEFT, padx=(2, 8))

        r2 = ttk.Frame(lf1)
        r2.pack(fill=tk.X, pady=(4, 2))
        ttk.Checkbutton(r2, text="显隐(display)", variable=self.var_ret_vis).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Checkbutton(r2, text="旋转(rotate)", variable=self.var_ret_rot).pack(side=tk.LEFT, padx=(0, 8))
        ttk.Checkbutton(r2, text="弹道(ballistic)", variable=self.var_ret_bal).pack(side=tk.LEFT)

        r3 = ttk.Frame(lf1)
        r3.pack(fill=tk.X, pady=2)
        ttk.Button(r3, text="下发分划板总配置", command=self._push_reticle_overall).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(r3, text="重置4枪模拟数据并下发", command=self._reset_reticle_sim).pack(side=tk.LEFT, expand=True, fill=tk.X, padx=2)
        ttk.Button(lf1, text="清空叠加裁剪框 (RETICLE_INFO_UPDATING count=0)",
                   command=self._clear_reticle_overlay).pack(fill=tk.X, pady=(2, 0))

        lf2 = ttk.LabelFrame(tab, text="当前模拟枪型与距离零位状态 (自动回复时同步更新)", padding=6)
        lf2.pack(fill=tk.BOTH, expand=True, pady=4)
        self.txt_reticle = tk.Text(lf2, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_reticle.pack(fill=tk.BOTH, expand=True)

    def _build_ctrl_tab_cov(self):
        tab = ttk.Frame(self.nb_ctrl, padding=8)
        self.nb_ctrl.add(tab, text="协议覆盖矩阵")
        self.txt_cov = tk.Text(tab, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_cov.pack(fill=tk.BOTH, expand=True)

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
        ttk.Entry(tab, textvariable=self.var_selected_info, state="readonly").pack(fill=tk.X, pady=(0, 4))

        self.canvas = tk.Canvas(tab, bg="#14181E", highlightthickness=1, highlightbackground="#444")
        self.canvas.pack(fill=tk.BOTH, expand=True)
        self.canvas.bind("<Configure>", lambda _e: self._schedule_redraw())
        self.canvas.bind("<Button-1>", self._on_canvas_click)

    def _build_geo_audit_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="位置与大小合理性体检")
        self.txt_audit = tk.Text(tab, font=("Consolas", 10), wrap=tk.WORD)
        self.txt_audit.pack(fill=tk.BOTH, expand=True)

    def _build_geo_tree_tab(self):
        tab = ttk.Frame(self.nb_geo, padding=6)
        self.nb_geo.add(tab, text="LVGL 控件树 & STATE_DUMP")

        fbar = ttk.Frame(tab)
        fbar.pack(fill=tk.X, pady=(0, 4))
        ttk.Label(fbar, text="过滤:").pack(side=tk.LEFT)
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
        self.txt_state = tk.Text(st_f, width=32, font=("Consolas", 9), wrap=tk.WORD)
        self.txt_state.pack(fill=tk.BOTH, expand=True)

    def _build_log_panel(self, parent):
        tb = ttk.Frame(parent, padding=(0, 2))
        tb.pack(fill=tk.X)
        ttk.Label(tb, text="后台双向报文流水 & 主控处理日志 (同步实时输出到控制台)",
                  font=("Microsoft YaHei UI", 9, "bold")).pack(side=tk.LEFT)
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
        pv = self.var_playview.get().split(":")[0]
        sp = self.var_selfpass.get().split(":")[0]
        args = ["-W", "1024", "-H", "768", "-l", lang, "-v", pv, "-p", sp, "--host-port", str(port)]
        try:
            self.sim = simproc.SimProc(self.exe_path, args, headless=False)
            self.sim.start_and_connect()
            self.model.attach(self.sim)
            self._sync_policy()
            hello = self.sim.hello()
            self.model._emit("INFO", "已启动并连接 ZK1756 模拟器 port=%d" % self.sim.port, hello)
            self.model.send_resource_paths(self.var_album.get(), self.var_thumb.get())
            self.model.send_reticle_overall()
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
            self.model._emit("INFO", "已连接外部 ZK1756 模拟器 port=%d" % port, hello)
            self.model.send_reticle_overall()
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
            self.model._emit("INFO", "已断开并停止 ZK1756 模拟器")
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

        if getattr(self, "_auto_suite_done", False):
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

    def _push_hud_sample(self):
        if not self._ensure_connected():
            return
        self.model.send_notify("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": 42, "externalPower": 1, "batteryPercent": 88, "sdAvailableGB": 32.5,
        })
        self.model.send_notify("UiNotificationVideoZoomInfo", {"zoomValue": 4.5, "precision": 1})
        self.model.send_notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
        self.root.after(40, self._post_send_pump)

    def _push_att_range_sample(self):
        if not self._ensure_connected():
            return
        self.model.send_notify("UiNotificationCompassData", {"yaw": 45.0, "pitch": 3.5, "roll": -6.2})
        self.model.send_notify("UiNotificationRangeFinderStatus", {"state": 1})
        self.model.send_notify("UiNotificationRangeData", {"targetCount": 2, "firstDistance": 256.4, "lastDistance": 512.8})
        self.root.after(40, self._post_send_pump)

    def _inject_bad_unknown(self):
        if not self._ensure_connected():
            return
        ok, detail = self.sim.push_ipc(0x00010203, b"", ())
        self.model._emit("REJECT" if not ok else "TX->UI",
                         "坏帧(未知消息号) -> %s (%s)" % ("已拒收" if not ok else "意外放行", detail))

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

    # ------------------------------------------------------------------
    # 实景 & 几何绘制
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
        dst_w, dst_h = self._target_preview_size(1024, 768)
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
            tw, th = self._target_preview_size(1024, 768)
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

        audit = geo.audit_geometry(dump, canvas_w=1024, canvas_h=768, fb_w=1024, fb_h=768)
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
        scale = min(1.0, min(can_w / float(fb_w), can_h / float(fb_h))) if show_screen else min(can_w / float(fb_w), can_h / float(fb_h))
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
            "=== ZK1756 界面空间位置与大小合理性体检 ===",
            "当前识别屏幕: %s | 总结论: %s" % (a["screen_kind"], "PASS" if a["ok"] else "FAIL"),
            "画布: %dx%d | 节点=%d" % (a["canvas"]["w"], a["canvas"]["h"], a["stats"].get("nodes", 0)),
            "",
            "--- [1] 绝对红线错误 (越界 / 坐标错位 / 锚点异常: %d) ---" % len(a["errors"]),
        ]
        lines.extend(("  [FAIL] " + e for e in a["errors"]) if a["errors"] else ["  (无错误)"])
        lines.extend(["", "--- [2] 关键布局锚点 ---"])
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
            "当前枪: G%d (默认 G%d) | 枪数=%d 样式=%d 颜色=%d | 显示=%d 旋转=%d 弹道=%d" % (
                ret["cur_weapon"], ret["default_weapon"], ret["gun_count"],
                ret["style_count"], ret["color_count"], ret["visible"],
                ret["rotate"], ret["ballistic"],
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
        self.model._emit("INFO", "开始执行 ZK1756 一键全功能遍历测试...")

        def worker():
            try:
                import _kit
                import importlib
                cases_dir = os.path.join(HERE, "cases")
                if cases_dir not in sys.path:
                    sys.path.insert(0, cases_dir)
                self.sim.drain_tx(settle=0.05, timeout=0.5)
                self.model.auto_reply = True
                self.model.closed_loop = True
                self.model.result_code = 0
                self.model.reset_reticle_profiles()
                self.model.send_reticle_overall()
                env = _kit.Env(self.sim, "zk1756", os.path.join(HERE, "baseline"), False,
                               canvas_w=1024, canvas_h=768, fb_w=1024, fb_h=768, model=self.model)
                for mod_name in ("10_hud", "20_menu", "30_playback", "50_robust"):
                    mod = importlib.import_module(mod_name)
                    self.model._emit("INFO", ">>> 运行模块: %s" % mod.NAME)
                    mod.run(env)
                fails = env.failures()
                for fail_item in fails[:20]:
                    self.model._emit("REJECT", "  FAIL %s -> %s" % (fail_item["name"], fail_item["detail"]), fail_item)
                self.model._emit(
                    "INFO" if not fails else "REJECT",
                    "ZK1756 遍历完成: 检查项 %d, 失败 %d" % (len(env.checks), len(fails)),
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
    app = ZkHostSimulatorApp(root, auto_start=False)
    app._refresh_coverage_banner()

    for msg_name, struct_name, _desc in host_model.ZK1756_SUBSCRIBED_NOTIFICATIONS:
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

    # 验证几何校验、实景画布、点击与 RX<-UI 报文解析详情
    synthetic = {
        "roots": [{
            "name": "screen", "x": 0, "y": 0, "w": 1024, "h": 768,
            "nodes": [
                {"p": "0", "cls": "obj", "x": 0, "y": 718, "w": 1024, "h": 50, "rx": 0, "ry": 718},
                {"p": "1", "cls": "obj", "x": 20, "y": 77, "w": 180, "h": 428, "rx": 20, "ry": 77},
            ],
        }],
        "nodes_used": 2,
    }
    audit = geo.audit_geometry(synthetic, 1024, 768, 1024, 768)
    assert audit["ok"] and audit["screen_kind"] == "osd", audit
    app._last_dump = synthetic
    app._last_audit = audit
    app._node_by_path = {n.path: n for n in audit["nodes"]}
    app._populate_tree()
    app.canvas.config(width=800, height=600)
    root.update_idletasks()
    ppm = b"P6\n128 96\n255\n" + (b"\x20\x50\x70" * (128 * 96))
    app._last_frame_ppm = ppm
    app._screen_photo = tk.PhotoImage(data=ppm)
    app._last_frame_dims = (app._screen_photo.width(), app._screen_photo.height())
    app._redraw_canvas()
    assert len(app._hit_boxes) > 0

    app.model.auto_reply = False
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
    assert len(rx_iids) == 3, rx_iids
    app.log_tree.selection_set(rx_iids[0])
    app._on_log_select(None)
    txt = app.txt_log_detail.get("1.0", tk.END).strip()
    assert "MSG_4_REQ_RES_DEL_MEDIA_FILE" in txt and "mock_01.mp4" in txt, txt

    root.update_idletasks()
    root.destroy()
    print("[PASS] zk1756_host gui selftest: Tk UI, %d notifications, %d requests, %d responses, geo audit OK." % (
        len(host_model.ZK1756_SUBSCRIBED_NOTIFICATIONS),
        len(host_model.ZK1756_OUTBOUND_REQUESTS),
        len(host_model.ZK1756_SUBSCRIBED_RESPONSES),
    ))
    return 0


def main():
    parser = argparse.ArgumentParser(description="ZK1756 9341 host simulator GUI")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--port", type=int, default=29351)
    parser.add_argument("--auto-start", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args()
    if args.selftest:
        return run_selftest()
    root = tk.Tk()
    ZkHostSimulatorApp(root, exe_path=args.exe, auto_start=args.auto_start, port=args.port)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
