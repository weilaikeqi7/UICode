"""Left rail: Ctrl+K search, multi-transport connection, policies, and adaptive D-pad."""

from __future__ import annotations

from typing import Any

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QFileDialog,
    QFrame,
    QGridLayout,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QPushButton,
    QScrollArea,
    QSpinBox,
    QVBoxLayout,
    QWidget,
)

from .controls import ControlBinding
from .sections import SectionCard, _make_bindings

_QUICK_TAGS = (
    ("全部", ""),
    ("电量", "电量"),
    ("云台", "云台"),
    ("弹窗", "弹窗"),
    ("自检", "自检"),
    ("语言", "语言"),
    ("分划", "分划"),
    ("故障", "故障"),
)


class LaunchPanel(QScrollArea):
    action_triggered = Signal(str)
    value_changed = Signal(str, object)
    search_changed = Signal(str)
    board_connect_requested = Signal(str, int)
    trace_load_requested = Signal(str)
    trace_step_requested = Signal(bool)

    def __init__(self, schema: dict[str, Any], parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        self.setFrameShape(QFrame.NoFrame)
        self.bindings: dict[str, ControlBinding] = {}
        self._transport_mode = "sim"

        container = QWidget()
        container.setObjectName("LeftPanel")
        layout = QVBoxLayout(container)
        layout.setContentsMargins(12, 12, 12, 12)
        layout.setSpacing(10)

        # 1. Global Ctrl+K Command Palette & Quick Capability Filter
        search_card = QFrame(container)
        search_card.setObjectName("Card")
        s_lay = QVBoxLayout(search_card)
        s_lay.setContentsMargins(10, 8, 10, 10)
        s_lay.setSpacing(6)
        hdr = QHBoxLayout()
        title = QLabel("全局能力搜索 (Ctrl+K)", search_card)
        title.setObjectName("CardTitle")
        hdr.addWidget(title)
        hdr.addStretch(1)
        s_lay.addLayout(hdr)
        self.search_input = QLineEdit(search_card)
        self.search_input.setPlaceholderText("搜: 电量 / 百分比 / 云台 / 弹窗 / 坏点...")
        self.search_input.setClearButtonEnabled(True)
        self.search_input.textChanged.connect(self.search_changed.emit)
        s_lay.addWidget(self.search_input)

        tag_grid = QGridLayout()
        tag_grid.setContentsMargins(0, 0, 0, 0)
        tag_grid.setHorizontalSpacing(4)
        tag_grid.setVerticalSpacing(4)
        for idx, (label, tag) in enumerate(_QUICK_TAGS):
            btn = QPushButton(label, search_card)
            btn.setCursor(Qt.PointingHandCursor)
            btn.clicked.connect(lambda _c=False, t=tag: self.search_input.setText(t))
            tag_grid.addWidget(btn, idx // 4, idx % 4)
        s_lay.addLayout(tag_grid)
        layout.addWidget(search_card)

        # 2. Local Simulator Launch Card
        launch = schema.get("launch_options", []) or []
        self._launch_card = SectionCard("启动 / 连接 (本地模拟器 UIBG)", launch,
                                        self.action_triggered.emit,
                                        self.value_changed.emit,
                                        self.bindings, columns=1,
                                        buttons_first=True, parent=container)
        layout.addWidget(self._launch_card)

        # 3. Remote Linux Board Agent Card (hidden unless transport == board)
        self._board_card = self._build_board_card(container)
        self._board_card.hide()
        layout.addWidget(self._board_card)

        # 4. Trace Replay Card (hidden unless transport == replay)
        self._replay_card = self._build_replay_card(container)
        self._replay_card.hide()
        layout.addWidget(self._replay_card)

        # 5. Policy & Result Options
        policies = schema.get("policies", []) or []
        results = schema.get("result_options", []) or []
        if policies or results:
            layout.addWidget(SectionCard("策略 / 应答", policies + results,
                                         self.action_triggered.emit,
                                         self.value_changed.emit,
                                         self.bindings, columns=1, parent=container))

        # 6. Adaptive D-Pad
        remote = schema.get("remote_controls", []) or []
        if remote:
            layout.addWidget(self._remote_card(remote, container))
        layout.addStretch(1)
        self.setWidget(container)

    def _build_board_card(self, parent: QWidget) -> QWidget:
        card = QFrame(parent)
        card.setObjectName("Card")
        lay = QVBoxLayout(card)
        lay.setContentsMargins(10, 8, 10, 10)
        lay.setSpacing(6)
        title = QLabel("Linux 实机联调 (board_agent TCP)", card)
        title.setObjectName("CardTitle")
        lay.addWidget(title)

        row = QHBoxLayout()
        self.board_host = QLineEdit("192.168.1.10", card)
        self.board_host.setPlaceholderText("板卡 IP")
        self.board_port = QSpinBox(card)
        self.board_port.setRange(1024, 65535)
        self.board_port.setValue(29390)
        row.addWidget(self.board_host, 1)
        row.addWidget(self.board_port)
        lay.addLayout(row)

        btns = QHBoxLayout()
        conn = QPushButton("连接实机板卡", card)
        conn.setObjectName("start_and_connect")
        conn.clicked.connect(lambda _c=False: self.board_connect_requested.emit(
            self.board_host.text().strip(), int(self.board_port.value())))
        stop = QPushButton("断开", card)
        stop.setObjectName("stop_simulator")
        stop.clicked.connect(lambda _c=False: self.action_triggered.emit("stop_simulator"))
        btns.addWidget(conn, 1)
        btns.addWidget(stop)
        lay.addLayout(btns)

        hint = QLabel("提示：板端需先启动 tools/board_agent/board_agent。", card)
        hint.setObjectName("Hint")
        hint.setWordWrap(True)
        lay.addWidget(hint)
        return card

    def _build_replay_card(self, parent: QWidget) -> QWidget:
        card = QFrame(parent)
        card.setObjectName("Card")
        lay = QVBoxLayout(card)
        lay.setContentsMargins(10, 8, 10, 10)
        lay.setSpacing(6)
        title = QLabel("Trace 离线回放 (.jsonl)", card)
        title.setObjectName("CardTitle")
        lay.addWidget(title)

        self.trace_path = QLineEdit("", card)
        self.trace_path.setPlaceholderText("选择或输入 .jsonl 录包路径")
        lay.addWidget(self.trace_path)

        row1 = QHBoxLayout()
        browse = QPushButton("浏览...", card)
        browse.clicked.connect(self._pick_trace)
        load_btn = QPushButton("加载 Trace", card)
        load_btn.clicked.connect(lambda _c=False: self.trace_load_requested.emit(self.trace_path.text().strip()))
        row1.addWidget(browse)
        row1.addWidget(load_btn, 1)
        lay.addLayout(row1)

        row2 = QHBoxLayout()
        step_btn = QPushButton("单步下一帧", card)
        step_btn.clicked.connect(lambda _c=False: self.trace_step_requested.emit(False))
        all_btn = QPushButton("全量回放", card)
        all_btn.clicked.connect(lambda _c=False: self.trace_step_requested.emit(True))
        row2.addWidget(step_btn, 1)
        row2.addWidget(all_btn, 1)
        lay.addLayout(row2)
        return card

    def _pick_trace(self):
        path, _ = QFileDialog.getOpenFileName(self, "选择 9341 Trace 文件", "", "JSON Lines (*.jsonl);;All (*)")
        if path:
            self.trace_path.setText(path)
            self.trace_load_requested.emit(path)

    def set_transport_mode(self, mode: str):
        self._transport_mode = mode
        self._launch_card.setVisible(mode == "sim")
        self._board_card.setVisible(mode == "board")
        self._replay_card.setVisible(mode == "replay")

    def _remote_card(self, controls: list[dict[str, Any]], parent: QWidget) -> QWidget:
        card = QFrame(parent)
        card.setObjectName("Card")
        outer = QVBoxLayout(card)
        outer.setContentsMargins(10, 8, 10, 10)
        outer.setSpacing(7)
        title = QLabel("遥控", card)
        title.setObjectName("CardTitle")
        outer.addWidget(title)

        keys, extra = [], []
        for control in controls:
            (extra if control["type"] in ("spin", "entry", "select") else keys).append(control)

        grid = QGridLayout()
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setHorizontalSpacing(6)
        grid.setVerticalSpacing(6)
        positions = {
            "remote_up": (0, 1),
            "remote_enter": (1, 1),
            "remote_down": (2, 1),
            "remote_open_menu": (1, 0),
            "remote_esc": (1, 2), "remote_escape": (1, 2),
            "remote_close_menu": (1, 2), "remote_close_all_menus": (0, 2),
            "remote_close_all": (0, 2),
        }
        pending = []
        for control in keys:
            binding = ControlBinding(control, self.action_triggered.emit,
                                     self.value_changed.emit, card)
            self.bindings[control["id"]] = binding
            if control["id"] in positions:
                row, column = positions[control["id"]]
                grid.addWidget(binding.widget, row, column)
                binding.widget.setMinimumHeight(30)
            else:
                pending.append(binding)
        for column in range(3):
            grid.setColumnStretch(column, 1)
        outer.addLayout(grid)

        if pending:
            flow = QGridLayout()
            flow.setContentsMargins(0, 0, 0, 0)
            flow.setHorizontalSpacing(6)
            flow.setVerticalSpacing(6)
            for index, binding in enumerate(pending):
                flow.addWidget(binding.widget, index // 2, index % 2)
            flow.setColumnStretch(0, 1)
            flow.setColumnStretch(1, 1)
            outer.addLayout(flow)

        if extra:
            hint = QLabel("键盘：↑ ↓ 移动　Enter 确认　Esc 返回", card)
            hint.setObjectName("Hint")
            hint.setWordWrap(True)
            outer.addWidget(hint)
            holder = QWidget(card)
            extras_layout = QVBoxLayout(holder)
            extras_layout.setContentsMargins(0, 0, 0, 0)
            _make_bindings(extra, self.action_triggered.emit, self.value_changed.emit,
                           holder, self.bindings)
            for control_id in [control["id"] for control in extra]:
                binding = self.bindings[control_id]
                row = QHBoxLayout()
                row.setContentsMargins(0, 0, 0, 0)
                binding.label.setAlignment(Qt.AlignLeft | Qt.AlignVCenter)
                row.addWidget(binding.label)
                row.addWidget(binding.inline_widget(), 1)
                extras_layout.addLayout(row)
            outer.addWidget(holder)
        return card

    def set_values(self, values: dict[str, Any]):
        for control_id, value in values.items():
            binding = self.bindings.get(control_id)
            if binding is not None:
                binding.set_value(value)
