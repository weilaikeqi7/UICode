from __future__ import annotations

import json
import time

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (
    QHBoxLayout,
    QLabel,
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
        layout.setContentsMargins(10, 8, 10, 10)
        layout.setSpacing(6)
        buttons = QHBoxLayout()
        buttons.setContentsMargins(0, 0, 0, 0)
        buttons.setSpacing(6)
        self.count_label = QLabel("0 条")
        self.count_label.setObjectName("Hint")
        clear = QPushButton("清空")
        export = QPushButton("导出报告")
        clear.setToolTip("清空协议日志")
        export.setToolTip("导出覆盖矩阵、最近一次几何体检与最近 200 条日志为 Markdown")
        clear.clicked.connect(self.clear_requested.emit)
        export.clicked.connect(self.export_requested.emit)
        buttons.addWidget(clear)
        buttons.addWidget(export)
        buttons.addWidget(self.count_label)
        buttons.addStretch(1)
        layout.addLayout(buttons)
        self.splitter = QSplitter(Qt.Horizontal)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["时间", "方向", "消息与处理摘要"])
        self.tree.setAlternatingRowColors(True)
        self.tree.setUniformRowHeights(True)
        self.tree.setRootIsDecorated(False)
        self.tree.header().setStretchLastSection(True)
        self.tree.setColumnWidth(0, 76)
        self.tree.setColumnWidth(1, 74)
        self.tree.itemSelectionChanged.connect(self._show_detail)
        self.splitter.addWidget(self.tree)
        self.detail = QPlainTextEdit()
        self.detail.setReadOnly(True)
        self.detail.setPlaceholderText("选中一条报文查看完整字段")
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
        color = "#4CC38A" if "TX" in direction else "#5AA0E8" if "RX" in direction else "#E5534B" if direction in ("REJECT", "ERROR") else "#8C99A7"
        item.setForeground(1, QColor(color))
        item.setForeground(2, QColor("#C6D0DA"))
        self.tree.addTopLevelItem(item)
        self._records.append(record)
        if len(self._records) > 3000:
            self._records = self._records[-2000:]
            while self.tree.topLevelItemCount() > 2000:
                self.tree.takeTopLevelItem(0)
        self.count_label.setText("%d 条" % self.tree.topLevelItemCount())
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
        self.count_label.setText("0 条")
