"""Three-column console: launch rail | canvas | product controls."""

from __future__ import annotations

import json
import time
from typing import Any

from PySide6.QtCore import QEvent, QSettings, QTimer, Qt
from PySide6.QtGui import QCloseEvent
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
    QSplitter,
    QTabWidget,
    QTextEdit,
    QVBoxLayout,
    QWidget,
)

from .products import get_product, product_list
from .schema import load_schema
from .widgets.control_page import ControlPage
from .widgets.geometry_panel import GeometryPanel
from .widgets.launch_panel import LaunchPanel
from .widgets.log_panel import LogPanel
from .widgets.workflow_panel import WorkflowPanel
from .worker_client import WorkerClient

CONNECTED_COLOR = "#4CC38A"
DISCONNECTED_COLOR = "#E5534B"
IDLE_COLOR = "#8C99A7"


class StatusChip(QLabel):
    """Small pill in the top bar: a state dot plus one short fact."""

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
        self.setWindowTitle("UnifiedBSHost — BS7535 / RG26C / ZK1756")
        self.setMinimumSize(1180, 760)
        self.resize(1600, 980)
        self.worker = WorkerClient(self)
        self.worker.event_received.connect(self._on_event)
        self.worker.stderr_received.connect(self._on_stderr)
        self.worker.process_error.connect(self._on_process_error)
        self.worker.started_changed.connect(self._on_worker_started)
        self.schema: dict[str, Any] = {}
        self.bindings = {}
        self.control_pages: dict[str, ControlPage] = {}
        self.current_product = ""
        self._connected = False
        self._building = True
        self._workflow_running = False
        self._control_sync_gen = 0
        self._pending_controls: dict[str, int] = {}
        # 应用级事件过滤：无论焦点落在哪个子控件（按钮/画布等），
        # 键盘 ↑↓/Enter/Esc 都优先路由到遥控，避免被子控件吞掉。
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
        self.launch_panel.action_triggered.connect(self._on_action)
        self.launch_panel.value_changed.connect(self._on_value)
        self.launch_panel.setMinimumWidth(268)
        self.launch_panel.setMaximumWidth(380)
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
        self.control_tabs.setMinimumWidth(320)
        self.main_splitter.addWidget(self.control_tabs)
        self.main_splitter.setStretchFactor(0, 0)
        self.main_splitter.setStretchFactor(1, 1)
        self.main_splitter.setStretchFactor(2, 0)
        self.main_splitter.setSizes([300, 900, 430])
        self.body_splitter.addWidget(self.main_splitter)

        self.bottom_tabs = QTabWidget()
        self.bottom_tabs.setDocumentMode(True)
        self.log_panel = LogPanel()
        self.log_panel.clear_requested.connect(lambda: self._on_action("clear_logs"))
        self.log_panel.export_requested.connect(lambda: self._on_action("export_report"))
        self.workflow_panel = WorkflowPanel()
        self.workflow_panel.auto_requested.connect(lambda: self._run_auto())
        self.workflow_panel.selftest_requested.connect(self._run_selftest)
        self.workflow_panel.suite_requested.connect(lambda: self._run_suite())
        self.bottom_tabs.addTab(self.log_panel, "协议日志")
        self.bottom_tabs.addTab(self.workflow_panel, "自动走查")
        self.body_splitter.addWidget(self.bottom_tabs)
        self.body_splitter.setStretchFactor(0, 1)
        self.body_splitter.setStretchFactor(1, 0)
        self.body_splitter.setSizes([700, 260])
        root_layout.addWidget(self.body_splitter, 1)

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
        self._restore_layout()
        self._building = False
        initial = product or product_list()[0].key
        index = self.product_selector.findData(initial)
        if index >= 0:
            self.product_selector.setCurrentIndex(index)
        if self.current_product == "":
            self._select_product(initial)

    # ------------------------------------------------------------------ chrome
    def _build_top_bar(self) -> QWidget:
        bar = QFrame()
        bar.setObjectName("TopBar")
        bar.setFixedHeight(46)
        layout = QHBoxLayout(bar)
        layout.setContentsMargins(16, 0, 16, 0)
        layout.setSpacing(14)

        mark = QLabel("UNIFIED&nbsp;HOST", bar)
        mark.setObjectName("AppMark")
        mark.setTextFormat(Qt.RichText)
        layout.addWidget(mark)
        sub = QLabel("模拟器控制台", bar)
        sub.setObjectName("AppSub")
        layout.addWidget(sub)
        layout.addSpacing(10)

        self.product_selector = QComboBox(bar)
        for item in product_list():
            self.product_selector.addItem(item.title, item.key)
        self.product_selector.setMinimumWidth(120)
        layout.addWidget(self.product_selector)

        self.connection_label = StatusChip("未连接", bar)
        self.connection_label.setMinimumWidth(170)
        layout.addWidget(self.connection_label)

        self.coverage_chip = StatusChip("覆盖 —", bar)
        layout.addWidget(self.coverage_chip)
        self.audit_chip = StatusChip("几何 —", bar)
        layout.addWidget(self.audit_chip)

        layout.addStretch(1)
        hint = QLabel("↑ ↓ 遥控　Enter 确认　Esc 返回", bar)
        hint.setObjectName("Hint")
        layout.addWidget(hint)
        return bar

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
            self.launch_panel.action_triggered.connect(self._on_action)
            self.launch_panel.value_changed.connect(self._on_value)
            self.launch_panel.setMinimumWidth(268)
            self.launch_panel.setMaximumWidth(380)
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
            self.bindings = dict(self.launch_panel.bindings)
            for tab in self.schema.get("left_tabs", []):
                page = ControlPage(tab)
                page.action_triggered.connect(self._on_action)
                page.value_changed.connect(self._on_value)
                title = tab.get("label", tab.get("title", tab.get("id", "")))
                self.control_tabs.addTab(page, str(title))
                self.control_pages[tab.get("id", title)] = page
                self.bindings.update(page.bindings)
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
                self.log_panel.add_record({"direction": "STDERR", "summary": line,
                                           "time": time.time()})

    def closeEvent(self, event: QCloseEvent):
        self._save_layout()
        self.state_timer.stop()
        self.frame_timer.stop()
        self.worker.stop()
        super().closeEvent(event)

    # ------------------------------------------------------------------ layout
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

    # ------------------------------------------------------------------ status
    def set_connection(self, connected: bool, text: str):
        self.connection_label.set_state(CONNECTED_COLOR if connected else DISCONNECTED_COLOR, text)

    # ------------------------------------------------------------------ events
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
            self.set_connection(connected, ("端口 %s" % port) if connected and port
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
        elif event_type == "shutdown":
            pass

    def _apply_state(self, ok, result, error, expected_gen=None):
        if not ok or not isinstance(result, dict):
            return
        if expected_gen is None or expected_gen == self._control_sync_gen:
            self._apply_values(result.get("values") or {})
        for page in self.control_pages.values():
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
            port = result.get("port")
            self.set_connection(True, ("端口 %s" % port) if port else "已连接")
        else:
            self.set_connection(False, "未连接")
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
            if self._pending_controls.get(control_id, 0) > 0:
                continue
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
        self.coverage_chip.set_state(IDLE_COLOR, "notify %s · request %s · response %s"
                                     % (notify, request, response))
        ok = bool(audit.get("ok")) if audit else None
        if ok is None:
            self.audit_chip.set_state(IDLE_COLOR, "几何 —")
        else:
            self.audit_chip.set_state(CONNECTED_COLOR if ok else DISCONNECTED_COLOR,
                                      "几何 %s" % ("PASS" if ok else "FAIL"))

    # ------------------------------------------------------------------ input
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
        for binding in self.bindings.values():
            if binding.is_editing():
                binding.flush()
                break

    def _on_value(self, control_id, value):
        if self._workflow_running and control_id not in (
                "show_screen", "show_wireframe", "show_hidden", "show_unclipped", "tree_filter"):
            return
        self._send_control_value(control_id, value)
        if control_id in ("show_screen", "show_wireframe", "show_hidden", "show_unclipped"):
            self.geometry.set_view_values({control_id: value})
            if control_id == "show_screen" and value:
                self._poll_frame()
        elif control_id == "tree_filter":
            if not self.geometry.tree_filter.hasFocus() and self.geometry.tree_filter.text() != str(value):
                self.geometry.tree_filter.setText(str(value))

    def _on_view_value(self, control_id, value):
        if not self._building:
            self._send_control_value(control_id, value)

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
        self._flush_focused_control()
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
            self.log_panel.add_record({"direction": "ERROR", "summary": error, "time": time.time()})
        elif isinstance(result, dict) and result.get("path"):
            self.log_panel.add_record({"direction": "INFO", "summary": "报告已导出: %s" % result["path"],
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
                            self.log_panel.add_record({"direction": "ERROR", "summary": error,
                                                       "time": time.time()})
                            if not ok and self._connected else None, timeout_ms=4000)

    def _remote_control_for_key(self, key):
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
        return control_id if control_id in self.bindings else None

    @staticmethod
    def _is_text_input(widget):
        return isinstance(widget, (QLineEdit, QPlainTextEdit, QTextEdit,
                                   QAbstractSpinBox, QComboBox, QAbstractItemView))

    def eventFilter(self, obj, event):
        # 在事件到达焦点子控件之前拦截遥控键，保证键盘始终能驱动模拟器。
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
