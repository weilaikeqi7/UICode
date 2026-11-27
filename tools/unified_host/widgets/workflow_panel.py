from __future__ import annotations

import json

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

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        row = QHBoxLayout()
        self.auto_button = QPushButton("一键全自动遍历测试")
        self.selftest_button = QPushButton("离线自检")
        self.suite_button = QPushButton("完整回归")
        self.auto_button.clicked.connect(self.auto_requested.emit)
        self.selftest_button.clicked.connect(self.selftest_requested.emit)
        self.suite_button.clicked.connect(self.suite_requested.emit)
        row.addWidget(self.auto_button)
        row.addWidget(self.selftest_button)
        row.addWidget(self.suite_button)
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
        self.auto_button.setEnabled(not running)
        self.selftest_button.setEnabled(not running)
        self.suite_button.setEnabled(not running)
        self.status.setText(text if running else "就绪")
        if running:
            self.progress.setRange(0, 0)
        else:
            self.progress.setRange(0, 100)
            self.progress.setValue(0)

    def add_progress(self, payload: dict):
        name = payload.get("name", "")
        self.status.setText("%s %s" % (payload.get("type", ""), name))
        total = int(payload.get("total", 0) or 0)
        index = int(payload.get("index", 0) or 0)
        if total > 0:
            self.progress.setRange(0, total)
            self.progress.setValue(index)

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
