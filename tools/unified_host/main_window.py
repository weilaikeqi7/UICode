"""Three-column v2 workbench: search + transport/remote | canvas + diff | capabilities + crafter."""

from __future__ import annotations

import json
import time
from typing import Any

from PySide6.QtCore import QEvent, QSettings, QTimer, Qt
from PySide6.QtGui import QCloseEvent, QKeySequence, QShortcut
from PySide6.QtWidgets import (
    QAbstractItemView,
    QAbstractSpinBox,
    QApplication,
    QComboBox,
    QFileDialog,
    QFrame,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QMainWindow,
    QPlainTextEdit,
    QPushButton,
    QSplitter,
    QTabWidget,
    QTextEdit,
    QVBoxLayout,
    QWidget,
)

from .products import product_list
from .schema import load_schema
from .widgets.control_page import ControlPage
from .widgets.controls import NO_WHEEL_WIDGET_TYPES
from .widgets.geometry_panel import GeometryPanel
from .widgets.launch_panel import LaunchPanel
from .widgets.log_panel import LogPanel
from .widgets.new_product_dialog import NewProductDialog
from .widgets.packet_crafter import PacketCrafterTab
from .widgets.workflow_panel import WorkflowPanel
from .worker_client import WorkerClient

CONNECTED_COLOR = "#4CC38A"
DISCONNECTED_COLOR = "#E5534B"
WARNING_COLOR = "#E8B65A"
IDLE_COLOR = "#8C99A7"


class StatusChip(QLabel):
    def __init__(self, text: str = "", parent=None):
        super().__init__(parent)
        self.setObjectName("StatChip")
        self.setTextFormat(Qt.RichText)
        self.set_state(IDLE_COLOR, text or "—")

    def set_state(self, color: str, text: str):
        self.setText("<span style='color:%s'>●</span>&nbsp;%s" % (color, text))


class MainWindow(QMainWindow):
    def __init__(self, product: str | None = None):
        super().__init__()
        self.setWindowTitle("UnifiedBSHost v2 — 9341 插件化设备孪生测试工作台")
        self.setMinimumSize(1180, 760)
        self.resize(1640, 1000)
        self.worker = WorkerClient(self)
        self.worker.event_received.connect(self._on_event)
        self.worker.stderr_received.connect(self._on_stderr)
        self.worker.process_error.connect(self._on_process_error)
        self.worker.started_changed.connect(self._on_worker_started)

        self.schema: dict[str, Any] = {}
        self.bindings = {}
        self.control_pages: dict[str, ControlPage] = {}
        self.packet_crafter: PacketCrafterTab | None = None
        self.search_page: ControlPage | None = None
        self.search_tab_index: int = -1
        self.current_product = ""
        self._connected = False
        self._building = True
        self._workflow_running = False
        self._control_sync_gen = 0
        self._pending_controls: dict[str, int] = {}
        self._search_query = ""
        QApplication.instance().installEventFilter(self)

        root = QWidget()
        root.setObjectName("Root")
        root_layout = QVBoxLayout(root)
        root_layout.setContentsMargins(0, 0, 0, 0)
        root_layout.setSpacing(0)

        root_layout.addWidget(self._build_top_bar())

        self.body_splitter = QSplitter(Qt.Vertical)
        self.body_splitter.setChildrenCollapsible(False)
        self.main_splitter = QSplitter(Qt.Horizontal)
        self.main_splitter.setChildrenCollapsible(False)

        self.launch_panel = LaunchPanel({"launch_options": [], "policies": [],
                                         "result_options": [], "remote_controls": []})
        self._connect_launch_panel(self.launch_panel)
        self.launch_panel.setMinimumWidth(285)
        self.launch_panel.setMaximumWidth(400)
        self.main_splitter.addWidget(self.launch_panel)

        self.geometry = GeometryPanel()
        self.geometry.check_screen.toggled.connect(lambda value: self._on_view_value("show_screen", value))
        self.geometry.check_wireframe.toggled.connect(lambda value: self._on_view_value("show_wireframe", value))
        self.geometry.check_hidden.toggled.connect(lambda value: self._on_view_value("show_hidden", value))
        self.geometry.check_unclipped.toggled.connect(lambda value: self._on_view_value("show_unclipped", value))
        self.geometry.tree_filter.textChanged.connect(lambda value: self._on_view_value("tree_filter", value))
        self.geometry.canvas.node_selected.connect(self._on_node_selected)
        self.geometry.node_selected.connect(self._on_node_selected)
        self.worker.frame_received.connect(self.geometry.canvas.set_frame)
        self.main_splitter.addWidget(self.geometry)

        self.control_tabs = QTabWidget()
        self.control_tabs.setObjectName("ControlTabs")
        self.control_tabs.setDocumentMode(True)
        self.control_tabs.setMinimumWidth(340)
        self.main_splitter.addWidget(self.control_tabs)
        self.main_splitter.setStretchFactor(0, 0)
        self.main_splitter.setStretchFactor(1, 1)
        self.main_splitter.setStretchFactor(2, 0)
        self.main_splitter.setSizes([315, 860, 465])
        self.body_splitter.addWidget(self.main_splitter)

        self.bottom_tabs = QTabWidget()
        self.bottom_tabs.setDocumentMode(True)
        self.log_panel = LogPanel()
        self.log_panel.clear_requested.connect(lambda: self._on_action("clear_logs"))
        self.log_panel.export_requested.connect(lambda: self._on_action("export_report"))
        self.log_panel.trace_record_toggled.connect(self._on_trace_record_toggled)

        self.workflow_panel = WorkflowPanel()
        self.workflow_panel.auto_requested.connect(lambda: self._run_auto())
        self.workflow_panel.selftest_requested.connect(self._run_selftest)
        self.workflow_panel.suite_requested.connect(lambda: self._run_suite())
        self.workflow_panel.faults_requested.connect(lambda: self._run_fault_matrix())
        self.bottom_tabs.addTab(self.log_panel, "协议时序线")
        self.bottom_tabs.addTab(self.workflow_panel, "自动化与故障矩阵")
        self.body_splitter.addWidget(self.bottom_tabs)
        self.body_splitter.setStretchFactor(0, 1)
        self.body_splitter.setStretchFactor(1, 0)
        self.body_splitter.setSizes([720, 260])
        root_layout.addWidget(self.body_splitter, 1)

        self.setCentralWidget(root)
        self.product_selector.currentIndexChanged.connect(self._on_product_changed)
        self.transport_selector.currentIndexChanged.connect(self._on_transport_changed)

        QShortcut(QKeySequence("Ctrl+K"), self, activated=self._focus_search)

        self.state_timer = QTimer(self)
        self.state_timer.setInterval(1000)
        self.state_timer.timeout.connect(self._poll_state)
        self.frame_timer = QTimer(self)
        self.frame_timer.setInterval(600)
        self.frame_timer.timeout.connect(self._poll_frame)
        self.state_timer.start()
        self.frame_timer.start()
        self._restore_layout()
        self._building = False
        initial = product or product_list()[0].key
        index = self.product_selector.findData(initial)
        if index >= 0:
            self.product_selector.setCurrentIndex(index)
        if self.current_product == "":
            self._select_product(initial)

    def _focus_search(self):
        self.launch_panel.search_input.setFocus()
        self.launch_panel.search_input.selectAll()

    def _connect_launch_panel(self, panel: LaunchPanel):
        panel.action_triggered.connect(self._on_action)
        panel.value_changed.connect(self._on_value)
        panel.search_changed.connect(self._on_search_changed)
        panel.board_connect_requested.connect(self._on_board_connect)
        panel.trace_load_requested.connect(self._on_trace_load)
        panel.trace_step_requested.connect(self._on_trace_step)

    # ------------------------------------------------------------------ chrome
    def _build_top_bar(self) -> QWidget:
        bar = QFrame()
        bar.setObjectName("TopBar")
        bar.setFixedHeight(48)
        layout = QHBoxLayout(bar)
        layout.setContentsMargins(14, 0, 14, 0)
        layout.setSpacing(10)

        mark = QLabel("UNIFIED&nbsp;HOST&nbsp;v2", bar)
        mark.setObjectName("AppMark")
        mark.setTextFormat(Qt.RichText)
        layout.addWidget(mark)

        self.product_selector = QComboBox(bar)
        self._refresh_product_selector()
        self.product_selector.setMinimumWidth(120)
        layout.addWidget(self.product_selector)

        add_prod_btn = QPushButton("+ 新增产品", bar)
        add_prod_btn.setToolTip("零代码创建新 9341 协议产品清单 (product.toml)")
        add_prod_btn.clicked.connect(self._open_new_product_wizard)
        layout.addWidget(add_prod_btn)

        self.transport_selector = QComboBox(bar)
        self.transport_selector.addItem("通道: 本地模拟器", "sim")
        self.transport_selector.addItem("通道: 实机板端 TCP", "board")
        self.transport_selector.addItem("通道: Trace 回放", "replay")
        layout.addWidget(self.transport_selector)

        self.connection_label = StatusChip("未连接", bar)
        self.connection_label.setMinimumWidth(150)
        layout.addWidget(self.connection_label)

        self.sync_chip = StatusChip("状态同步", bar)
        self.sync_chip.set_state(CONNECTED_COLOR, "状态同步")
        layout.addWidget(self.sync_chip)

        self.coverage_chip = StatusChip("覆盖 —", bar)
        layout.addWidget(self.coverage_chip)
        self.audit_chip = StatusChip("几何 —", bar)
        layout.addWidget(self.audit_chip)

        layout.addStretch(1)
        hint = QLabel("Ctrl+K 搜能力　↑ ↓ 遥控　Enter 确认　Esc 返回", bar)
        hint.setObjectName("Hint")
        layout.addWidget(hint)
        return bar

    def _refresh_product_selector(self):
        self.product_selector.blockSignals(True)
        self.product_selector.clear()
        for item in product_list():
            self.product_selector.addItem(item.title, item.key)
        self.product_selector.blockSignals(False)

    def _open_new_product_wizard(self):
        dlg = NewProductDialog(self)
        if dlg.exec() and dlg.created_product_id:
            self._refresh_product_selector()
            idx = self.product_selector.findData(dlg.created_product_id)
            if idx >= 0:
                self.product_selector.setCurrentIndex(idx)
                self._select_product(dlg.created_product_id)

    def _on_transport_changed(self):
        mode = self.transport_selector.currentData() or "sim"
        self.launch_panel.set_transport_mode(mode)

    # --------------------------------------------------------------- lifecycle
    def _on_product_changed(self, index):
        if self._building:
            return
        product = self.product_selector.itemData(index)
        if product and product != self.current_product:
            if self._workflow_running:
                self.product_selector.setCurrentIndex(self.product_selector.findData(self.current_product))
                self.log_panel.add_record({"direction": "ERROR", "summary": "请等待当前测试结束再切换产品",
                                           "time": time.time()})
                return
            self._select_product(product)

    def _select_product(self, product: str):
        self.current_product = product
        self._connected = False
        self.worker.stop()
        self.schema = load_schema(product)
        self._building = True
        try:
            old = self.launch_panel
            self.launch_panel = LaunchPanel(self.schema)
            self._connect_launch_panel(self.launch_panel)
            self.launch_panel.set_transport_mode(self.transport_selector.currentData() or "sim")
            self.launch_panel.setMinimumWidth(285)
            self.launch_panel.setMaximumWidth(400)
            self.main_splitter.replaceWidget(0, self.launch_panel)
            old.hide()
            old.deleteLater()

            while self.control_tabs.count():
                page = self.control_tabs.widget(0)
                self.control_tabs.removeTab(0)
                page.hide()
                page.setParent(None)
                page.deleteLater()
            self.control_pages.clear()
            self.search_page = None
            self.search_tab_index = -1

            self.bindings = dict(self.launch_panel.bindings)
            for tab in self.schema.get("left_tabs", []):
                page = ControlPage(tab)
                page.action_triggered.connect(self._on_action)
                page.value_changed.connect(self._on_value)
                title = tab.get("label", tab.get("title", tab.get("id", "")))
                self.control_tabs.addTab(page, str(title))
                self.control_pages[tab.get("id", title)] = page
                self.bindings.update(page.bindings)

            self.packet_crafter = PacketCrafterTab(self.control_tabs)
            self.packet_crafter.send_packet_requested.connect(self._on_send_raw_packet)
            self.packet_crafter.delay_rule_requested.connect(self._on_delay_rule)
            self.control_tabs.addTab(self.packet_crafter, "协议发包 & 延迟")

            self.log_panel.clear()
            self.workflow_panel.tree.clear()
            self.geometry.canvas.clear_frame()
            self.geometry.set_inspection({})
        finally:
            self._building = False
        self._pending_controls.clear()
        self._control_sync_gen += 1
        self.set_connection(False, "Worker 启动中")
        self.coverage_chip.set_state(IDLE_COLOR, "覆盖 —")
        self.audit_chip.set_state(IDLE_COLOR, "几何 —")
        self.worker.start(product)

    # --------------------------------------------------------------- search tab
    @staticmethod
    def _referenced_controls(value) -> set[str]:
        refs: set[str] = set()
        if isinstance(value, dict):
            if set(value) == {"control"}:
                ref = value.get("control")
                if isinstance(ref, str) and ref:
                    refs.add(ref)
            else:
                for item in value.values():
                    refs.update(MainWindow._referenced_controls(item))
        elif isinstance(value, list):
            for item in value:
                refs.update(MainWindow._referenced_controls(item))
        return refs

    def _on_search_changed(self, text: str):
        self._search_query = text.strip().lower()
        if self.search_tab_index >= 0 and self.search_tab_index < self.control_tabs.count():
            w = self.control_tabs.widget(self.search_tab_index)
            self.control_tabs.removeTab(self.search_tab_index)
            if w is not None:
                w.deleteLater()
            self.search_page = None
            self.search_tab_index = -1
        if not self._search_query:
            return

        matched_groups = []
        for tab in self.schema.get("left_tabs", []):
            tab_label = str(tab.get("label", ""))
            for group in tab.get("groups", []):
                ctrls = list(group.get("controls", []) or [])
                if not ctrls:
                    continue
                g_text = " ".join([
                    str(group.get("label", "")),
                    str(group.get("keywords", "")),
                    str(group.get("description", "")),
                ]).lower()
                if self._search_query in g_text:
                    picked = ctrls
                else:
                    direct_ids = set()
                    for c in ctrls:
                        hay = " ".join([
                            str(c.get("id", "")), str(c.get("label", "")),
                            str(c.get("keywords", "")), str(c.get("note", "")),
                        ]).lower()
                        if self._search_query in hay:
                            direct_ids.add(c["id"])
                    if not direct_ids:
                        continue
                    keep_ids = set(direct_ids)
                    for c in ctrls:
                        if c["id"] in direct_ids:
                            keep_ids.update(self._referenced_controls(c.get("action")))
                    picked = [c for c in ctrls if c["id"] in keep_ids]

                matched_groups.append({
                    "id": group.get("id", ""),
                    "label": "[%s] %s" % (tab_label, group.get("label", "")) if tab_label else group.get("label", ""),
                    "description": group.get("description", ""),
                    "controls": picked,
                })

        if not matched_groups:
            matched_groups = [{
                "id": "grp_search_hits",
                "label": "匹配「%s」(0 个)" % text.strip(),
                "controls": [{
                    "id": "__empty_hint__", "parity_id": "__empty_hint__",
                    "type": "text", "label": "无匹配控件，请尝试：电量 / 外接 / 百分比 / 弹窗 / 自检 / 云台",
                    "default": "无匹配控件",
                }],
            }]
            tab_title = "搜索 (0)"
        else:
            tab_title = "搜索 (%d组)" % len(matched_groups)

        search_tab_def = {
            "id": "__search__",
            "label": "搜索结果",
            "groups": matched_groups,
        }
        page = ControlPage(search_tab_def)
        page.action_triggered.connect(self._on_action)
        page.value_changed.connect(self._on_value)
        for cid, b in page.bindings.items():
            if cid in self.bindings:
                b.set_value(self._current_binding_value(self.bindings[cid]), force=True)
        self.search_page = page
        self.search_tab_index = self.control_tabs.insertTab(0, page, tab_title)
        self.control_tabs.setCurrentIndex(0)

    @staticmethod
    def _current_binding_value(binding):
        k = binding.kind
        if k == "check":
            return binding.widget.isChecked()
        if k == "select":
            return binding.widget.currentData()
        if k in ("spin", "slider"):
            return binding.widget.value()
        if k == "entry":
            return binding.widget.text()
        if k == "text":
            return binding.widget.toPlainText()
        return None

    # --------------------------------------------------------------- worker callbacks
    def _on_worker_started(self, running):
        if running:
            self.set_connection(False, "Worker 已启动")
        else:
            self._connected = False
            self._workflow_running = False
            self._set_workflow_controls_enabled(True)
            self.workflow_panel.set_running(False)
            self.set_connection(False, "Worker 已停止")

    def _on_process_error(self, message):
        self.set_connection(False, "进程错误")
        self.log_panel.add_record({"direction": "ERROR", "summary": message, "time": time.time()})

    def _on_stderr(self, text):
        for line in text.splitlines():
            if line.strip():
                self.log_panel.add_record({"direction": "STDERR", "summary": line, "time": time.time()})

    def closeEvent(self, event: QCloseEvent):
        self._save_layout()
        self.state_timer.stop()
        self.frame_timer.stop()
        self.worker.stop()
        super().closeEvent(event)

    def _save_layout(self):
        settings = QSettings()
        settings.setValue("ui/window", self.saveGeometry())
        settings.setValue("ui/main_split", self.main_splitter.saveState())
        settings.setValue("ui/body_split", self.body_splitter.saveState())

    def _restore_layout(self):
        settings = QSettings()
        geometry = settings.value("ui/window")
        if geometry is not None:
            self.restoreGeometry(geometry)
        main_split = settings.value("ui/main_split")
        if main_split is not None:
            self.main_splitter.restoreState(main_split)
        body_split = settings.value("ui/body_split")
        if body_split is not None:
            self.body_splitter.restoreState(body_split)

    def set_connection(self, connected: bool, text: str):
        self.connection_label.set_state(CONNECTED_COLOR if connected else DISCONNECTED_COLOR, text)

    def _on_event(self, event_type: str, payload: dict[str, Any]):
        if event_type == "ready":
            self.set_connection(False, "Worker 就绪")
            self.worker.request("state", callback=self._apply_state)
        elif event_type == "controls":
            self._apply_values(payload.get("values") or {})
        elif event_type == "inspection":
            self.geometry.set_inspection(payload)
            self._update_status(payload.get("coverage") or {}, payload.get("audit") or {})
            if self.geometry.check_screen.isChecked():
                self._poll_frame()
        elif event_type == "log":
            self.log_panel.add_record(payload)
        elif event_type == "log_cleared":
            self.log_panel.clear()
        elif event_type == "status":
            if payload.get("auto_running") or payload.get("selftest_running") or payload.get("suite_running") or payload.get("fault_running"):
                self._workflow_running = True
                if self.workflow_panel.suite_button.isEnabled():
                    text = ("完整回归运行中" if payload.get("suite_running")
                            else "故障注入矩阵运行中" if payload.get("fault_running")
                            else "自动遍历运行中" if payload.get("auto_running")
                            else "离线自检运行中")
                    self.workflow_panel.set_running(True, text)
            if "connected" not in payload:
                return
            connected = bool(payload.get("connected"))
            self._connected = connected
            port = payload.get("port")
            tmode = payload.get("transport", "sim")
            prefix = "实机 " if tmode == "board" else ""
            self.set_connection(connected, ("%s端口 %s" % (prefix, port)) if connected and port
                                else ("已连接" if connected else "未连接"))
        elif event_type == "workflow_progress":
            self.workflow_panel.add_progress(payload)
        elif event_type == "workflow_result":
            self._workflow_running = False
            self._set_workflow_controls_enabled(True)
            if payload.get("kind") == "suite":
                self._show_suite_result(payload)
            else:
                self.workflow_panel.set_result(payload)
        elif event_type == "suite_progress":
            self.workflow_panel.add_suite_progress(payload)

    def _apply_state(self, ok, result, error, expected_gen=None):
        if not ok or not isinstance(result, dict):
            return
        if expected_gen is None or expected_gen == self._control_sync_gen:
            self._apply_values(result.get("values") or {})
        if self.packet_crafter and isinstance(result.get("delay_rules"), dict):
            self.packet_crafter.update_delay_rules(result["delay_rules"])
        for page in self.control_pages.values():
            for _control_id, binding in page.bindings.items():
                if binding.control["type"] == "text":
                    source = binding.control.get("source")
                    if source == "coverage":
                        binding.set_value(json.dumps(result.get("coverage", {}), ensure_ascii=False, indent=2, default=str))
                    elif source == "reticle":
                        binding.set_value(json.dumps(result.get("reticle", {}), ensure_ascii=False, indent=2, default=str))
                    elif source == "state":
                        binding.set_value(json.dumps(result.get("model_state", {}), ensure_ascii=False, indent=2, default=str))
        self._connected = bool(result.get("connected"))
        port = result.get("port")
        self.set_connection(self._connected, ("端口 %s" % port) if self._connected and port else ("已连接" if self._connected else "未连接"))

    def _apply_values(self, values):
        if self._building:
            return
        any_editing = False
        for control_id, value in values.items():
            if self._pending_controls.get(control_id, 0) > 0:
                continue
            binding = self.bindings.get(control_id)
            if binding:
                if binding.is_editing():
                    any_editing = True
                binding.set_value(value)
            if self.search_page and control_id in self.search_page.bindings:
                sb = self.search_page.bindings[control_id]
                if sb.is_editing():
                    any_editing = True
                sb.set_value(value)
        if any_editing:
            self.sync_chip.set_state(WARNING_COLOR, "草稿编辑中 · 冻结覆盖")
        else:
            self.sync_chip.set_state(CONNECTED_COLOR, "状态同步")
        self.geometry.set_view_values(values)

    def _update_status(self, coverage, audit):
        def count(value):
            if isinstance(value, dict):
                return len(value)
            if isinstance(value, (list, tuple, set)):
                return len(value)
            return value or 0
        notify = count(coverage.get("notify_done", coverage.get("notifications", {})))
        request = count(coverage.get("req_done", coverage.get("requests", {})))
        response = count(coverage.get("rsp_done", coverage.get("responses", {})))
        self.coverage_chip.set_state(IDLE_COLOR, "N %s · Q %s · R %s" % (notify, request, response))
        ok = bool(audit.get("ok")) if audit else None
        if ok is None:
            self.audit_chip.set_state(IDLE_COLOR, "几何 —")
        else:
            self.audit_chip.set_state(CONNECTED_COLOR if ok else DISCONNECTED_COLOR,
                                      "几何 %s" % ("PASS" if ok else "FAIL"))

    # ------------------------------------------------------------------ input & commands
    def _send_control_value(self, control_id, value):
        self._control_sync_gen += 1
        self._pending_controls[control_id] = self._pending_controls.get(control_id, 0) + 1

        def _done(_ok, _result, _error, cid=control_id):
            remaining = self._pending_controls.get(cid, 0) - 1
            if remaining > 0:
                self._pending_controls[cid] = remaining
            else:
                self._pending_controls.pop(cid, None)

        self.worker.request("set_control", {"id": control_id, "value": value}, callback=_done)

    def _flush_focused_control(self):
        focus = self.focusWidget()
        if focus is None:
            return
        pools = list(self.bindings.values())
        if self.search_page is not None:
            pools.extend(self.search_page.bindings.values())
        for binding in pools:
            if binding.is_editing():
                binding.flush()
                break

    def _on_value(self, control_id, value):
        if self._workflow_running and control_id not in (
                "show_screen", "show_wireframe", "show_hidden", "show_unclipped", "tree_filter"):
            return
        main_b = self.bindings.get(control_id)
        if main_b is not None and not main_b.is_editing() and self._current_binding_value(main_b) != value:
            main_b.set_value(value, force=True)
        if self.search_page is not None:
            search_b = self.search_page.bindings.get(control_id)
            if search_b is not None and not search_b.is_editing() and self._current_binding_value(search_b) != value:
                search_b.set_value(value, force=True)
        self._send_control_value(control_id, value)
        if control_id in ("show_screen", "show_wireframe", "show_hidden", "show_unclipped"):
            self.geometry.set_view_values({control_id: value})
            if control_id == "show_screen" and value:
                self._poll_frame()

    def _on_view_value(self, control_id, value):
        if not self._building:
            self._send_control_value(control_id, value)

    def _on_node_selected(self, node):
        text = "path=%s | cls=%s | x=%s y=%s w=%s h=%s | vis=%s | text=%s" % (
            node["path"], node["cls"], node["x"], node["y"], node["w"], node["h"],
            not node["hidden"], node["text"])
        binding = self.bindings.get("selected_node_info")
        if binding:
            binding.set_value(text)
            self.worker.request("set_control", {"id": "selected_node_info", "value": text})

    def _on_action(self, control_id: str):
        if self._workflow_running and control_id not in ("clear_logs", "export_report"):
            return
        self._flush_focused_control()
        if control_id == "export_report":
            path, _ = QFileDialog.getSaveFileName(self, "导出测试报告", "bs-host-report.md", "Markdown (*.md)")
            if not path:
                return
            self.worker.request("execute_action", {"id": control_id, "params": {"path": path}}, callback=self._action_done)
            return
        self.worker.request("execute_action", {"id": control_id}, callback=self._action_done)

    def _on_board_connect(self, host: str, port: int):
        self.set_connection(False, "连接实机 %s:%d..." % (host, port))
        self.worker.request("connect_board", {"host": host, "port": port}, callback=self._action_done)

    def _on_trace_record_toggled(self, enabled: bool):
        self.worker.request("toggle_trace_record", {"enabled": enabled}, callback=self._action_done)

    def _on_trace_load(self, path: str):
        if path:
            self.worker.request("load_trace", {"path": path}, callback=self._action_done)

    def _on_trace_step(self, replay_all: bool):
        self.worker.request("step_trace", {"all": replay_all}, callback=self._action_done)

    def _on_send_raw_packet(self, params: dict):
        self.worker.request("send_raw_packet", params, callback=self._action_done)

    def _on_delay_rule(self, params: dict):
        self.worker.request("set_delay_rule", params, callback=lambda ok, res, err: (
            self.packet_crafter.update_delay_rules((res or {}).get("delay_rules") or {})
            if ok and self.packet_crafter else self._action_done(ok, res, err)
        ))

    def _action_done(self, ok, result, error):
        if not ok:
            self.log_panel.add_record({"direction": "ERROR", "summary": error, "time": time.time()})
        elif isinstance(result, dict) and result.get("path"):
            self.log_panel.add_record({"direction": "INFO", "summary": "操作成功 -> %s" % result["path"],
                                       "time": time.time()})

    def _set_workflow_controls_enabled(self, enabled):
        self.launch_panel.setEnabled(enabled)
        self.product_selector.setEnabled(enabled)
        for page in self.control_pages.values():
            page.setEnabled(enabled)

    def _begin_workflow(self, text):
        self._workflow_running = True
        self._set_workflow_controls_enabled(False)
        self.bottom_tabs.setCurrentWidget(self.workflow_panel)
        self.workflow_panel.set_running(True, text)

    def _workflow_start_failed(self, error):
        self._workflow_running = False
        self._set_workflow_controls_enabled(True)
        self.workflow_panel.set_running(False)
        self.workflow_panel.status.setText(error)

    def _run_auto(self):
        self._begin_workflow("自动遍历运行中")
        self.worker.request("auto", callback=lambda ok, _r, err: self._workflow_start_failed(err) if not ok else None)

    def _run_selftest(self):
        self._begin_workflow("离线自检运行中")
        self.worker.request("selftest", callback=lambda ok, _r, err: self._workflow_start_failed(err) if not ok else None)

    def _run_suite(self):
        self._begin_workflow("完整回归运行中")
        self.worker.request("suite", callback=lambda ok, _r, err: self._workflow_start_failed(err) if not ok else None)

    def _run_fault_matrix(self):
        self._begin_workflow("故障注入矩阵运行中")
        self.worker.request("fault_matrix", callback=lambda ok, _r, err: self._workflow_start_failed(err) if not ok else None)

    def _show_suite_result(self, result):
        self._workflow_running = False
        checks = []
        for item in (result or {}).get("results", []):
            for check in item.get("checks", []):
                checks.append({"name": "%s / %s" % (item.get("name"), check.get("name")),
                               "ok": check.get("ok"), "detail": check.get("detail", "")})
        self.workflow_panel.set_result({"status": (result or {}).get("status", "FAIL"),
                                        "checks": checks,
                                        "failures": [check for check in checks if not check["ok"]],
                                        "error": (result or {}).get("error", "")})

    def _poll_state(self):
        if self.worker.running:
            gen = self._control_sync_gen
            self.worker.request("state",
                                callback=lambda ok, result, error, expected_gen=gen:
                                self._apply_state(ok, result, error, expected_gen),
                                timeout_ms=3000)

    def _poll_frame(self):
        if self._workflow_running:
            return
        if not self._connected or not self.worker.running or self.geometry.currentIndex() != 0:
            return
        if not self.geometry.check_screen.isChecked():
            return
        self.worker.request("frame", callback=lambda ok, _result, error:
                            self.log_panel.add_record({"direction": "ERROR", "summary": error, "time": time.time()})
                            if not ok and self._connected else None, timeout_ms=4000)

    def _remote_control_for_key(self, key):
        mapping = {
            Qt.Key_Up: "remote_up", Qt.Key_Down: "remote_down",
            Qt.Key_Return: "remote_enter", Qt.Key_Enter: "remote_enter",
            Qt.Key_Escape: "remote_escape",
        }
        control_id = mapping.get(key)
        if control_id == "remote_escape":
            esc_id = str((self.schema.get("product") == "rg26c" and "remote_close_menu") or
                         (self.schema.get("product") == "bs7535" and "remote_esc") or
                         "remote_escape")
            control_id = esc_id if esc_id in self.bindings else (
                "remote_close_menu" if "remote_close_menu" in self.bindings else "remote_esc"
            )
        return control_id if control_id in self.bindings else None

    @staticmethod
    def _is_text_input(widget):
        return isinstance(widget, (QLineEdit, QPlainTextEdit, QTextEdit,
                                   QAbstractSpinBox, QComboBox, QAbstractItemView))

    def eventFilter(self, obj, event):
        if event.type() == QEvent.Wheel and isinstance(obj, NO_WHEEL_WIDGET_TYPES):
            event.ignore()
            return True
        if event.type() == QEvent.KeyPress and not event.isAutoRepeat():
            if (QApplication.activeModalWidget() is None
                    and self._connected and self.worker.running
                    and not self._workflow_running
                    and not self._is_text_input(self.focusWidget())):
                control_id = self._remote_control_for_key(event.key())
                if control_id:
                    self._on_action(control_id)
                    return True
        return super().eventFilter(obj, event)

    def keyPressEvent(self, event):
        if self._is_text_input(self.focusWidget()):
            super().keyPressEvent(event)
            return
        control_id = self._remote_control_for_key(event.key())
        if control_id:
            self._on_action(control_id)
            event.accept()
            return
        super().keyPressEvent(event)
