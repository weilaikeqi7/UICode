"""Left rail: launch arguments, policies, manual responses and the D-pad."""

from __future__ import annotations

from typing import Any

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QFrame,
    QGridLayout,
    QHBoxLayout,
    QLabel,
    QScrollArea,
    QVBoxLayout,
    QWidget,
)

from .controls import ControlBinding
from .sections import SectionCard, _make_bindings


class LaunchPanel(QScrollArea):
    """Narrow column of launch / policy / response controls plus remote keys.

    The previous generation stacked four full-width group boxes inside a
    250 px scroll area, so only the first was ever visible.  Here each group
    is a compact card in one vertical rail, and the remote keys are drawn as a
    real D-pad instead of a row of full-width buttons.
    """

    action_triggered = Signal(str)
    value_changed = Signal(str, object)

    def __init__(self, schema: dict[str, Any], parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        self.setFrameShape(QFrame.NoFrame)
        self.bindings: dict[str, ControlBinding] = {}
        container = QWidget()
        container.setObjectName("LeftPanel")
        layout = QVBoxLayout(container)
        layout.setContentsMargins(12, 12, 12, 12)
        layout.setSpacing(10)

        launch = schema.get("launch_options", []) or []
        self._launch_card = SectionCard("启动 / 连接", launch,
                                        self.action_triggered.emit,
                                        self.value_changed.emit,
                                        self.bindings, columns=1, parent=container)
        layout.addWidget(self._launch_card)

        policies = schema.get("policies", []) or []
        results = schema.get("result_options", []) or []
        if policies or results:
            layout.addWidget(SectionCard("策略 / 应答", policies + results,
                                         self.action_triggered.emit,
                                         self.value_changed.emit,
                                         self.bindings, columns=1, parent=container))

        remote = schema.get("remote_controls", []) or []
        if remote:
            layout.addWidget(self._remote_card(remote, container))
        layout.addStretch(1)
        self.setWidget(container)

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
            # in_menu / state spinners belong beside the pad, not on it.
            (extra if control["type"] in ("spin", "entry", "select") else keys).append(control)

        pad = {control["id"]: control for control in keys}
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
