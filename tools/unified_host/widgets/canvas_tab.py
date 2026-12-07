"""Live frame tab with wireframe options and visual baseline diff controls."""

from __future__ import annotations

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import QCheckBox, QHBoxLayout, QLabel, QPushButton, QVBoxLayout, QWidget

from .canvas_view import CanvasView


class CanvasTab(QWidget):
    node_selected = Signal(dict)

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 10, 10, 10)
        layout.setSpacing(8)

        self.options_bar = QWidget(self)
        self.options_bar.setObjectName("CanvasOptions")
        options = QHBoxLayout(self.options_bar)
        options.setContentsMargins(0, 0, 0, 0)
        options.setSpacing(12)
        self.check_screen = QCheckBox("实景帧")
        self.check_wireframe = QCheckBox("控件线框")
        self.check_hidden = QCheckBox("隐藏控件")
        self.check_unclipped = QCheckBox("未裁剪框")
        self.check_diff = QCheckBox("视觉 Diff")
        self.btn_capture_baseline = QPushButton("设为基线帧")
        self.check_screen.setChecked(True)
        for check in (self.check_screen, self.check_wireframe,
                      self.check_hidden, self.check_unclipped, self.check_diff):
            options.addWidget(check)
        options.addWidget(self.btn_capture_baseline)
        options.addStretch(1)
        self.legend = QLabel("选中 <b>青</b>　越界 <b style='color:#E5534B'>红</b>　"
                             "文字 <b style='color:#30D158'>绿</b>　图片 <b style='color:#FF9F0A'>橙</b>", self)
        self.legend.setObjectName("Hint")
        self.legend.setTextFormat(Qt.RichText)
        options.addWidget(self.legend)
        layout.addWidget(self.options_bar)

        self.canvas = CanvasView(self)
        self.canvas.node_selected.connect(self.node_selected.emit)
        layout.addWidget(self.canvas, 1)

        self.node_details = QLabel("点击画布或控件树查看坐标、尺寸、文本与隐藏状态", self)
        self.node_details.setObjectName("NodeDetails")
        self.node_details.setTextInteractionFlags(Qt.TextSelectableByMouse)
        self.node_details.setWordWrap(False)
        layout.addWidget(self.node_details)

        self.btn_capture_baseline.clicked.connect(self._on_capture_baseline)

    def _on_capture_baseline(self):
        if self.canvas.capture_baseline():
            self.check_diff.setChecked(True)
            self.node_details.setText("已捕获当前帧作为像素 Diff 基线")
