from __future__ import annotations

from typing import Any

from PySide6.QtCore import Signal
from PySide6.QtWidgets import QFormLayout, QGroupBox, QScrollArea, QVBoxLayout, QWidget

from .controls import ControlBinding


class GlobalBar(QScrollArea):
    action_triggered = Signal(str)
    value_changed = Signal(str, object)

    def __init__(self, schema: dict[str, Any], parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.setMaximumHeight(250)
        self.bindings: dict[str, ControlBinding] = {}
        container = QWidget(self)
        layout = QVBoxLayout(container)
        sections = (
            ("启动 / 连接", schema.get("launch_options", [])),
            ("策略 / 状态", schema.get("policies", [])),
            ("应答", schema.get("result_options", [])),
            ("遥控", schema.get("remote_controls", [])),
        )
        for title, controls in sections:
            if not controls:
                continue
            box = QGroupBox(title, container)
            form = QFormLayout(box)
            for control in controls:
                binding = ControlBinding(control, self.action_triggered.emit,
                                         self.value_changed.emit, box)
                self.bindings[control["id"]] = binding
                binding.add_to_form(form)
            layout.addWidget(box)
        layout.addStretch(1)
        self.setWidget(container)

    def set_values(self, values: dict[str, Any]):
        for control_id, value in values.items():
            binding = self.bindings.get(control_id)
            if binding is not None:
                binding.set_value(value)
