"""Bottom protocol timeline with direction/keyword filters and JSONL Trace recording."""

from __future__ import annotations

import json
import time

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (
    QComboBox,
    QHBoxLayout,
    QLabel,
    QLineEdit,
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
    trace_record_toggled = Signal(bool)

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 8, 10, 10)
        layout.setSpacing(6)
        buttons = QHBoxLayout()
        buttons.setContentsMargins(0, 0, 0, 0)
        buttons.setSpacing(6)

        self.dir_filter = QComboBox()
        for label, val in (("全部方向", "ALL"), ("TX->UI", "TX"), ("RX<-UI", "RX"),
                           ("FAULT", "FAULT"), ("REJECT/ERR", "ERR")):
            self.dir_filter.addItem(label, val)
        self.dir_filter.currentIndexChanged.connect(self._rebuild_tree)
        buttons.addWidget(self.dir_filter)

        self.text_filter = QLineEdit()
        self.text_filter.setPlaceholderText("过滤消息号/摘要...")
        self.text_filter.setClearButtonEnabled(True)
        self.text_filter.setMaximumWidth(220)
        self.text_filter.textChanged.connect(self._rebuild_tree)
        buttons.addWidget(self.text_filter)

        self.trace_btn = QPushButton("录制 Trace (.jsonl)")
        self.trace_btn.setCheckable(True)
        self.trace_btn.toggled.connect(self._on_trace_toggled)
        buttons.addWidget(self.trace_btn)

        clear = QPushButton("清空")
        export = QPushButton("导出报告")
        clear.clicked.connect(self.clear_requested.emit)
        export.clicked.connect(self.export_requested.emit)
        buttons.addWidget(clear)
        buttons.addWidget(export)

        self.count_label = QLabel("0 条")
        self.count_label.setObjectName("Hint")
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
        self.tree.setColumnWidth(0, 82)
        self.tree.setColumnWidth(1, 78)
        self.tree.itemSelectionChanged.connect(self._show_detail)
        self.splitter.addWidget(self.tree)
        self.detail = QPlainTextEdit()
        self.detail.setReadOnly(True)
        self.detail.setPlaceholderText("选中一条报文查看完整字段（WiFi 密码等敏感字段已自动脱敏）")
        self.splitter.addWidget(self.detail)
        self.splitter.setStretchFactor(0, 2)
        self.splitter.setStretchFactor(1, 1)
        self.splitter.setSizes([900, 500])
        layout.addWidget(self.splitter, 1)
        self._records: list[dict] = []

    def _on_trace_toggled(self, checked: bool):
        self.trace_btn.setText("● 停止录制 Trace" if checked else "录制 Trace (.jsonl)")
        self.trace_record_toggled.emit(checked)

    @staticmethod
    def _format_time(value):
        if isinstance(value, (int, float)):
            return time.strftime("%H:%M:%S", time.localtime(float(value)))
        return str(value) if value else time.strftime("%H:%M:%S")

    def _matches_filter(self, record: dict) -> bool:
        direction = str(record.get("direction", "INFO"))
        df = self.dir_filter.currentData() or "ALL"
        if df == "TX" and "TX" not in direction:
            return False
        if df == "RX" and "RX" not in direction:
            return False
        if df == "FAULT" and direction != "FAULT":
            return False
        if df == "ERR" and direction not in ("REJECT", "ERROR", "STDERR"):
            return False
        needle = self.text_filter.text().strip().lower()
        if needle and needle not in (str(record.get("summary", "")) + " " + direction).lower():
            return False
        return True

    def _append_item(self, record: dict):
        direction = str(record.get("direction", "INFO"))
        item = QTreeWidgetItem([
            self._format_time(record.get("time")),
            direction,
            str(record.get("summary", "")),
        ])
        item.setData(0, Qt.UserRole, record)
        if direction == "FAULT":
            color = "#E8B65A"
        elif "TX" in direction:
            color = "#4CC38A"
        elif "RX" in direction:
            color = "#5AA0E8"
        elif direction in ("REJECT", "ERROR"):
            color = "#E5534B"
        else:
            color = "#8C99A7"
        item.setForeground(1, QColor(color))
        item.setForeground(2, QColor("#C6D0DA"))
        self.tree.addTopLevelItem(item)

    def _rebuild_tree(self):
        self.tree.setUpdatesEnabled(False)
        try:
            self.tree.clear()
            for record in self._records:
                if self._matches_filter(record):
                    self._append_item(record)
        finally:
            self.tree.setUpdatesEnabled(True)
        self.count_label.setText("%d / %d 条" % (self.tree.topLevelItemCount(), len(self._records)))

    def add_record(self, record: dict):
        self._records.append(record)
        if len(self._records) > 3000:
            self._records = self._records[-2000:]
            self._rebuild_tree()
            return
        if self._matches_filter(record):
            self._append_item(record)
            self.tree.scrollToBottom()
        self.count_label.setText("%d / %d 条" % (self.tree.topLevelItemCount(), len(self._records)))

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
        self.count_label.setText("0 / 0 条")
