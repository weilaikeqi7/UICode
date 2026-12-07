"""Workflow & automated matrix test panel (with Fault Matrix button)."""

from __future__ import annotations

from PySide6.QtCore import Signal
from PySide6.QtWidgets import (
    QHBoxLayout,
    QLabel,
    QProgressBar,
    QPushButton,
    QTreeWidget,
    QTreeWidgetItem,
    QVBoxLayout,
    QWidget,
)


class WorkflowPanel(QWidget):
    auto_requested = Signal()
    selftest_requested = Signal()
    suite_requested = Signal()
    faults_requested = Signal()

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        row = QHBoxLayout()
        self.auto_button = QPushButton("一键全自动遍历测试")
        self.selftest_button = QPushButton("离线自检")
        self.suite_button = QPushButton("完整回归")
        self.faults_button = QPushButton("故障注入回归")
        self.auto_button.clicked.connect(self.auto_requested.emit)
        self.selftest_button.clicked.connect(self.selftest_requested.emit)
        self.suite_button.clicked.connect(self.suite_requested.emit)
        self.faults_button.clicked.connect(self.faults_requested.emit)
        row.addWidget(self.auto_button)
        row.addWidget(self.selftest_button)
        row.addWidget(self.suite_button)
        row.addWidget(self.faults_button)
        row.addStretch(1)
        layout.addLayout(row)
        self.status = QLabel("就绪")
        self.progress = QProgressBar()
        self.progress.setRange(0, 100)
        layout.addWidget(self.status)
        layout.addWidget(self.progress)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["状态", "检查项", "详情"])
        layout.addWidget(self.tree, 1)

    def set_running(self, running: bool, text="运行中"):
        for b in (self.auto_button, self.selftest_button, self.suite_button, self.faults_button):
            b.setEnabled(not running)
        self.status.setText(text if running else "就绪")
        if running:
            self.tree.clear()
            self.progress.setRange(0, 0)
        else:
            self.progress.setRange(0, 100)
            self.progress.setValue(0)

    def add_progress(self, payload: dict):
        kind = payload.get("kind", "")
        label = {"auto": "自动遍历", "selftest": "离线自检", "faults": "故障注入"}.get(kind, "自动化")
        phase = payload.get("progress_type", payload.get("type", ""))
        name = str(payload.get("name", ""))
        total = int(payload.get("total", 0) or 0)
        index = int(payload.get("index", 0) or 0)
        if total > 0:
            self.progress.setRange(0, total)
        if phase == "case_started":
            self.progress.setValue(max(0, index - 1))
            self.status.setText("%s %s：%s" % (label, ("%d/%d" % (index, total)) if total else "", name))
        elif phase == "case_finished":
            status = str(payload.get("status", "FAIL"))
            failures = [item for item in payload.get("checks", []) if not item.get("ok")]
            detail = str(payload.get("error", "") or "%d 项检查，%d 项失败" % (
                len(payload.get("checks", [])), len(failures)))
            QTreeWidgetItem(self.tree, [status, name, detail])
            self.progress.setValue(index)
            self.status.setText("%s %d/%d：%s %s" % (label, index, total, status, name))
        elif phase == "check_finished":
            status = "PASS" if payload.get("ok") else "FAIL"
            QTreeWidgetItem(self.tree, [status, name, str(payload.get("detail", ""))])
            self.progress.setValue(index)
            self.status.setText("%s %d/%d：%s %s" % (label, index, total, status, name))

    def add_suite_progress(self, payload: dict):
        item = payload.get("result", payload)
        event_type = item.get("progress_type", item.get("type", ""))
        total = int(item.get("total", 0) or 0)
        index = int(item.get("index", 0) or 0)
        if total > 0:
            self.progress.setRange(0, total)
            self.progress.setValue(min(index, total))
        name = str(item.get("name", ""))
        if event_type == "case_started":
            self.status.setText("完整回归 %s：%s" % (("%d/%d" % (index, total)) if total else "", name))
        elif event_type == "case_finished":
            status = str(item.get("status", "FAIL"))
            failures = [check for check in item.get("checks", []) if not check.get("ok")]
            detail = str(item.get("error", "") or "%d 项检查，%d 项失败" % (
                len(item.get("checks", [])), len(failures)))
            QTreeWidgetItem(self.tree, [status, name, detail])
            self.status.setText("完整回归 %d/%d：%s %s" % (index, total, status, name))

    def set_result(self, payload: dict):
        self.set_running(False)
        status = payload.get("status", "FAIL")
        self.status.setText("%s：%d 项检查，%d 项失败" % (
            status, len(payload.get("checks", [])), len(payload.get("failures", []))))
        self.progress.setRange(0, 100)
        self.progress.setValue(100 if status == "PASS" else 0)
        self.tree.clear()
        for check in payload.get("checks", []):
            QTreeWidgetItem(self.tree, ["PASS" if check.get("ok") else "FAIL",
                                        str(check.get("name", "")), str(check.get("detail", ""))])
        if payload.get("error"):
            QTreeWidgetItem(self.tree, ["FAIL", "exception", str(payload["error"])])
