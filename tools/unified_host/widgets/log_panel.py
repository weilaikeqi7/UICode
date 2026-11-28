from __future__ import annotations

import json
import time

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (
    QHBoxLayout,
    QPlainTextEdit,
    QPushButton,
    QSplitter,
    QTreeWidget,
    QTreeWidgetItem,
    QVBoxLayout,
    QWidget,
)


class LogPanel(QWidget):
    clear_requested = Signal()
    export_requested = Signal()

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        buttons = QHBoxLayout()
        clear = QPushButton("清空日志")
        export = QPushButton("导出测试报告(.md)")
        clear.clicked.connect(self.clear_requested.emit)
        export.clicked.connect(self.export_requested.emit)
        buttons.addWidget(clear)
        buttons.addWidget(export)
        buttons.addStretch(1)
        layout.addLayout(buttons)
        self.splitter = QSplitter(Qt.Horizontal)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["时间", "方向", "消息与处理摘要"])
        self.tree.header().setStretchLastSection(True)
        self.tree.itemSelectionChanged.connect(self._show_detail)
        self.splitter.addWidget(self.tree)
        self.detail = QPlainTextEdit()
        self.detail.setReadOnly(True)
        self.splitter.addWidget(self.detail)
        self.splitter.setStretchFactor(0, 2)
        self.splitter.setStretchFactor(1, 1)
        self.splitter.setSizes([900, 500])
        layout.addWidget(self.splitter, 1)
        self._records = []

    @staticmethod
    def _format_time(value):
        if isinstance(value, (int, float)):
            return time.strftime("%H:%M:%S", time.localtime(float(value)))
        # Legacy models use "HH:MM:SS.mmm" strings; adapter events use epoch
        # numbers.  Both must be accepted or the first protocol log raises in
        # the Qt signal slot and the panel silently stays empty.
        return str(value) if value else time.strftime("%H:%M:%S")

    def add_record(self, record: dict):
        item = QTreeWidgetItem([
            self._format_time(record.get("time")),
            str(record.get("direction", "INFO")), str(record.get("summary", "")),
        ])
        item.setData(0, Qt.UserRole, record)
        direction = str(record.get("direction", ""))
        color = "#66bb6a" if "TX" in direction else "#42a5f5" if "RX" in direction else "#ef5350" if direction in ("REJECT", "ERROR") else "#b0bec5"
        item.setForeground(1, QColor(color))
        self.tree.addTopLevelItem(item)
        self._records.append(record)
        if len(self._records) > 3000:
            self._records = self._records[-2000:]
            while self.tree.topLevelItemCount() > 2000:
                self.tree.takeTopLevelItem(0)
        self.tree.scrollToBottom()

    def _show_detail(self):
        item = self.tree.currentItem()
        if item is None:
            return
        record = item.data(0, Qt.UserRole) or {}
        self.detail.setPlainText(json.dumps(record, ensure_ascii=False, indent=2, default=str))

    def clear(self):
        self.tree.clear()
        self.detail.clear()
        self._records.clear()
