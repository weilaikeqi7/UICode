from __future__ import annotations

from typing import Any

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import QCheckBox, QHBoxLayout, QLabel, QVBoxLayout, QWidget

from .canvas_view import CanvasView


class CanvasTab(QWidget):
    """Live frame, wireframe overlay and the selected node readout."""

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
        options.setSpacing(16)
        self.check_screen = QCheckBox("实景帧")
        self.check_wireframe = QCheckBox("控件线框")
        self.check_hidden = QCheckBox("隐藏控件")
        self.check_unclipped = QCheckBox("未裁剪框")
        self.check_screen.setChecked(True)
        self.check_screen.setToolTip("每 600 ms 取一帧模拟器画面")
        self.check_wireframe.setToolTip("在画面上叠加审计后的控件边界")
        self.check_hidden.setToolTip("显示隐藏控件的边框与命中区域")
        self.check_unclipped.setToolTip("显示裁剪前的原始矩形，用于发现越界")
        for check in (self.check_screen, self.check_wireframe,
                      self.check_hidden, self.check_unclipped):
            options.addWidget(check)
        options.addStretch(1)
        self.legend = QLabel("选中 <b>青</b>　越界 <b style='color:#E5534B'>红</b>　"
                             "顶栏 <b style='color:#B266FF'>紫</b>　文字 <b style='color:#30D158'>绿</b>　"
                             "图片 <b style='color:#FF9F0A'>橙</b>", self)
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
