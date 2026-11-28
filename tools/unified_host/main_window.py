from __future__ import annotations

import json
from typing import Any

from PySide6.QtCore import QTimer, Qt
from PySide6.QtGui import QCloseEvent
from PySide6.QtWidgets import (
    QComboBox,
    QFileDialog,
    QHBoxLayout,
    QLabel,
    QMainWindow,
    QSplitter,
    QTabWidget,
    QVBoxLayout,
    QWidget,
)

from .products import get_product, product_list
from .schema import load_schema
from .widgets.control_page import ControlPage
from .widgets.geometry_panel import GeometryPanel
from .widgets.global_bar import GlobalBar
from .widgets.log_panel import LogPanel
from .widgets.workflow_panel import WorkflowPanel
from .worker_client import WorkerClient


class MainWindow(QMainWindow):
    def __init__(self, product: str | None = None):
        super().__init__()
        self.setWindowTitle("BS7535 / RG26C / ZK1756 统一主机工具")
        self.resize(1680, 1040)
        self.worker = WorkerClient(self)
        self.worker.event_received.connect(self._on_event)
        self.worker.stderr_received.connect(self._on_stderr)
        self.worker.process_error.connect(self._on_process_error)
        self.worker.started_changed.connect(self._on_worker_started)
        self.schema: dict[str, Any] = {}
        self.bindings = {}
        self.left_pages: dict[str, ControlPage] = {}
        self.current_product = ""
        self._connected = False
        self._building = True
        self._workflow_running = False

        root = QWidget()
        root_layout = QVBoxLayout(root)
        top = QHBoxLayout()
        top.addWidget(QLabel("产品"))
        self.product_selector = QComboBox()
        for item in product_list():
            self.product_selector.addItem(item.title, item.key)
        top.addWidget(self.product_selector)
        self.connection_label = QLabel("未连接")
        top.addWidget(self.connection_label)
        top.addStretch(1)
        root_layout.addLayout(top)

        self.global_bar = GlobalBar({"launch_options": [], "policies": [], "result_options": [],
                                     "remote_controls": []})
        self.global_bar.action_triggered.connect(self._on_action)
        self.global_bar.value_changed.connect(self._on_value)
        root_layout.addWidget(self.global_bar)

        self.main_splitter = QSplitter(Qt.Horizontal)
        left = QWidget()
        left_layout = QVBoxLayout(left)
        self.left_tabs = QTabWidget()
        left_layout.addWidget(self.left_tabs, 1)
        self.main_splitter.addWidget(left)
        self.geometry = GeometryPanel()
        self.geometry.check_screen.toggled.connect(lambda value: self._on_view_value("show_screen", value))
        self.geometry.check_wireframe.toggled.connect(lambda value: self._on_view_value("show_wireframe", value))
        self.geometry.check_hidden.toggled.connect(lambda value: self._on_view_value("show_hidden", value))
        self.geometry.check_unclipped.toggled.connect(lambda value: self._on_view_value("show_unclipped", value))
        self.geometry.tree_filter.textChanged.connect(lambda value: self._on_view_value("tree_filter", value))
        self.geometry.canvas.node_selected.connect(self._on_node_selected)
        self.worker.frame_received.connect(self.geometry.canvas.set_frame)
        self.main_splitter.addWidget(self.geometry)
        self.main_splitter.setStretchFactor(0, 0)
        self.main_splitter.setStretchFactor(1, 1)
        self.main_splitter.setSizes([620, 1040])
        root_layout.addWidget(self.main_splitter, 1)

        self.bottom_tabs = QTabWidget()
        self.log_panel = LogPanel()
        self.log_panel.clear_requested.connect(lambda: self._on_action("clear_logs"))
        self.log_panel.export_requested.connect(lambda: self._on_action("export_report"))
        self.workflow_panel = WorkflowPanel()
        self.workflow_panel.auto_requested.connect(lambda: self._run_auto())
        self.workflow_panel.selftest_requested.connect(self._run_selftest)
        self.workflow_panel.suite_requested.connect(lambda: self._run_suite())
        self.bottom_tabs.addTab(self.log_panel, "协议日志 / 详情")
        self.bottom_tabs.addTab(self.workflow_panel, "自动走查 / 自检 / 回归")
        root_layout.addWidget(self.bottom_tabs, 1)

        self.setCentralWidget(root)
        self.product_selector.currentIndexChanged.connect(self._on_product_changed)
        self.state_timer = QTimer(self)
        self.state_timer.setInterval(1000)
        self.state_timer.timeout.connect(self._poll_state)
        self.frame_timer = QTimer(self)
        self.frame_timer.setInterval(600)
        self.frame_timer.timeout.connect(self._poll_frame)
        self.state_timer.start()
        self.frame_timer.start()
        self._building = False
        initial = product or product_list()[0].key
        index = self.product_selector.findData(initial)
        if index >= 0:
            self.product_selector.setCurrentIndex(index)
        if self.current_product == "":
            self._select_product(initial)

    # ------------------------------------------------------------------ lifecycle
    def _on_product_changed(self, index):
        if self._building:
            return
        product = self.product_selector.itemData(index)
        if product and product != self.current_product:
            if self._workflow_running:
                self.product_selector.setCurrentIndex(self.product_selector.findData(self.current_product))
                self.log_panel.add_record({"direction": "ERROR", "summary": "请等待当前测试结束再切换产品",
                                           "time": __import__("time").time()})
                return
            self._select_product(product)

    def _select_product(self, product: str):
        self.current_product = product
        self._connected = False
        self.worker.stop()
        self.schema = load_schema(product)
        self._building = True
        try:
            old_bar = self.global_bar
            self.centralWidget().layout().removeWidget(old_bar)
            old_bar.hide()
            old_bar.setParent(None)
            old_bar.deleteLater()
            self.global_bar = GlobalBar(self.schema)
            self.global_bar.action_triggered.connect(self._on_action)
            self.global_bar.value_changed.connect(self._on_value)
            self.centralWidget().layout().insertWidget(1, self.global_bar)
            while self.left_tabs.count():
                page = self.left_tabs.widget(0)
                self.left_tabs.removeTab(0)
                page.hide()
                page.setParent(None)
                page.deleteLater()
            self.left_pages.clear()
            self.bindings = dict(self.global_bar.bindings)
            for tab in self.schema.get("left_tabs", []):
                page = ControlPage(tab)
                page.action_triggered.connect(self._on_action)
                page.value_changed.connect(self._on_value)
                self.left_tabs.addTab(page, tab.get("title", tab.get("id", "")))
                self.left_pages[tab.get("id", tab.get("title", ""))] = page
                self.bindings.update(page.bindings)
            self.log_panel.clear()
            self.workflow_panel.tree.clear()
            self.geometry.canvas.clear_frame()
            self.geometry.set_inspection({})
        finally:
            self._building = False
        self.connection_label.setText("%s：启动 Worker..." % get_product(product).title)
        self.worker.start(product)

    def _on_worker_started(self, running):
        if running:
            self.connection_label.setText("%s：Worker 已启动" % get_product(self.current_product).title)
        else:
            self._connected = False
            self._workflow_running = False
            self._set_workflow_controls_enabled(True)
            self.workflow_panel.set_running(False)
            self.connection_label.setText("%s：Worker 已停止" % get_product(self.current_product).title)

    def _on_process_error(self, message):
        self.connection_label.setText(message)
        self.log_panel.add_record({"direction": "ERROR", "summary": message, "time": __import__("time").time()})

    def _on_stderr(self, text):
        for line in text.splitlines():
            if line.strip():
                self.log_panel.add_record({"direction": "STDERR", "summary": line,
                                           "time": __import__("time").time()})

    def closeEvent(self, event: QCloseEvent):
        self.state_timer.stop()
        self.frame_timer.stop()
        self.worker.stop()
        super().closeEvent(event)

    # ------------------------------------------------------------------ events
    def _on_event(self, event_type: str, payload: dict[str, Any]):
        if event_type == "ready":
            self.connection_label.setText("%s：Worker 就绪" % get_product(self.current_product).title)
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
            # Automation status updates do not always include connection
            # state.  They must not turn a live simulator into "未连接" or
            # stop frame polling when a self-test finishes.
            if payload.get("auto_running") or payload.get("selftest_running") or payload.get("suite_running"):
                self._workflow_running = True
                if self.workflow_panel.suite_button.isEnabled():
                    text = "完整回归运行中（模拟器窗口可见）" if payload.get("suite_running") else \
                        "自动遍历运行中（模拟器窗口可见）" if payload.get("auto_running") else \
                        "离线自检运行中"
                    self.workflow_panel.set_running(True, text)
            if "connected" not in payload:
                return
            connected = bool(payload.get("connected"))
            self._connected = connected
            port = payload.get("port")
            self.connection_label.setText("%s：%s%s" % (
                get_product(self.current_product).title,
                "已连接" if connected else "未连接",
                (" port=%s" % port) if port else "",
            ))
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
        elif event_type == "shutdown":
            pass

    def _apply_state(self, ok, result, error):
        if not ok or not isinstance(result, dict):
            return
        self._apply_values(result.get("values") or {})
        for page in self.left_pages.values():
            for control_id, binding in page.bindings.items():
                if binding.control["type"] == "text":
                    source = binding.control.get("source")
                    if source == "coverage":
                        binding.set_value(json.dumps(result.get("coverage", {}), ensure_ascii=False,
                                                     indent=2, default=str))
                    elif source == "reticle":
                        binding.set_value(json.dumps(result.get("reticle", {}), ensure_ascii=False,
                                                     indent=2, default=str))
                    elif source == "state":
                        binding.set_value(json.dumps(result.get("model_state", {}), ensure_ascii=False,
                                                     indent=2, default=str))
        status = result.get("status") or {}
        self._connected = bool(result.get("connected"))
        if self._connected:
            self.connection_label.setText("%s：已连接 port=%s" % (
                get_product(self.current_product).title, result.get("port")))
        if result.get("auto_running") or result.get("selftest_running") or result.get("suite_running"):
            self._workflow_running = True
            if self.workflow_panel.suite_button.isEnabled():
                self.workflow_panel.set_running(
                    True, "完整回归运行中（模拟器窗口可见）" if result.get("suite_running")
                    else "自动遍历运行中（模拟器窗口可见）" if result.get("auto_running")
                    else "离线自检运行中")

    def _apply_values(self, values):
        if self._building:
            return
        for control_id, value in values.items():
            binding = self.bindings.get(control_id)
            if binding:
                binding.set_value(value)
        self.geometry.set_view_values(values)

    def _update_status(self, coverage, audit):
        def count(value):
            if isinstance(value, dict):
                return len(value)
            if isinstance(value, (list, tuple, set)):
                return len(value)
            return value or 0
        notify = count(coverage.get("notifications", coverage.get("notify", {})))
        request = count(coverage.get("requests", coverage.get("request", {})))
        response = count(coverage.get("responses", coverage.get("response", {})))
        self.connection_label.setText("%s：notify %s | request %s | response %s | geometry %s" % (
            get_product(self.current_product).title, notify, request, response,
            "PASS" if audit.get("ok") else "FAIL"))

    # ------------------------------------------------------------------ input
    def _on_value(self, control_id, value):
        if self._workflow_running and control_id not in (
                "show_screen", "show_wireframe", "show_hidden", "show_unclipped", "tree_filter"):
            return
        self.worker.request("set_control", {"id": control_id, "value": value})
        if control_id in ("show_screen", "show_wireframe", "show_hidden", "show_unclipped"):
            self.geometry.set_view_values({control_id: value})
            if control_id == "show_screen" and value:
                self._poll_frame()
        elif control_id == "tree_filter":
            self.geometry.tree_filter.setText(str(value))

    def _on_view_value(self, control_id, value):
        if not self._building:
            self.worker.request("set_control", {"id": control_id, "value": value})

    def _on_node_selected(self, node):
        text = "path=%s | cls=%s | x=%s y=%s w=%s h=%s | vis=%s | text=%s" % (
            node["path"], node["cls"], node["x"], node["y"], node["w"], node["h"],
            not node["hidden"], node["text"])
        for control_id in ("selected_info", "selected_node_info"):
            binding = self.bindings.get(control_id)
            if binding:
                binding.set_value(text)
                self.worker.request("set_control", {"id": control_id, "value": text})

    def _on_action(self, control_id: str):
        if self._workflow_running and control_id not in ("clear_logs", "export_report"):
            return
        if control_id == "export_report":
            path, _ = QFileDialog.getSaveFileName(self, "导出测试报告", "bs-host-report.md",
                                                  "Markdown (*.md)")
            if not path:
                return
            self.worker.request("execute_action", {"id": control_id, "params": {"path": path}},
                                callback=self._action_done)
            return
        self.worker.request("execute_action", {"id": control_id}, callback=self._action_done)

    def _action_done(self, ok, result, error):
        if not ok:
            self.log_panel.add_record({"direction": "ERROR", "summary": error,
                                       "time": __import__("time").time()})
        elif isinstance(result, dict) and result.get("path"):
            self.log_panel.add_record({"direction": "INFO", "summary": "报告已导出: %s" % result["path"],
                                       "time": __import__("time").time()})

    def _set_workflow_controls_enabled(self, enabled):
        self.global_bar.setEnabled(enabled)
        self.product_selector.setEnabled(enabled)
        for page in self.left_pages.values():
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
        self._begin_workflow("自动遍历运行中（模拟器窗口可见）")
        self.worker.request("auto", callback=self._automation_started)

    def _automation_started(self, ok, _result, error):
        if not ok:
            self._workflow_start_failed(error)

    def _run_selftest(self):
        self._begin_workflow("离线自检运行中")
        self.worker.request("selftest", callback=self._automation_started)

    def _run_suite(self):
        self._begin_workflow("完整回归运行中（模拟器窗口可见）")
        self.worker.request("suite", callback=self._suite_started)

    def _suite_started(self, ok, _result, error):
        if not ok:
            self._workflow_start_failed(error)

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
            self.worker.request("state", callback=self._apply_state, timeout_ms=3000)

    def _poll_frame(self):
        if self._workflow_running:
            return
        if not self._connected or not self.worker.running or self.geometry.currentIndex() != 0:
            return
        if not self.geometry.check_screen.isChecked():
            return
        self.worker.request("frame", callback=lambda ok, _result, error:
                            self.log_panel.add_record({"direction": "ERROR", "summary": error,
                                                       "time": __import__("time").time()})
                            if not ok and self._connected else None, timeout_ms=4000)

    def keyPressEvent(self, event):
        focus = self.focusWidget()
        if focus is not None and focus.metaObject().className() in (
                "QLineEdit", "QPlainTextEdit", "QTextEdit", "QSpinBox", "QDoubleSpinBox", "QComboBox"):
            super().keyPressEvent(event)
            return
        key = event.key()
        mapping = {
            Qt.Key_Up: "remote_up", Qt.Key_Down: "remote_down",
            Qt.Key_Return: "remote_enter", Qt.Key_Enter: "remote_enter",
            Qt.Key_Escape: "remote_escape",
        }
        control_id = mapping.get(key)
        if control_id == "remote_escape" and self.current_product == "rg26c":
            control_id = "remote_close_menu"
        if control_id == "remote_escape" and self.current_product == "bs7535":
            control_id = "remote_esc"
        if control_id and control_id in self.bindings:
            self._on_action(control_id)
            event.accept()
            return
        super().keyPressEvent(event)
