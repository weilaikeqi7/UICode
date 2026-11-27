from __future__ import annotations

from typing import Any, Callable

from PySide6.QtCore import Signal
from PySide6.QtWidgets import QFormLayout, QGroupBox, QScrollArea, QVBoxLayout, QWidget

from .controls import ControlBinding


class ControlPage(QScrollArea):
    action_triggered = Signal(str)
    value_changed = Signal(str, object)

    def __init__(self, tab: dict[str, Any], parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.tab = tab
        self.bindings: dict[str, ControlBinding] = {}
        container = QWidget(self)
        layout = QVBoxLayout(container)
        groups = tab.get("groups") or [{"title": tab.get("title", ""), "controls": tab.get("controls", [])}]
        for group in groups:
            box = QGroupBox(group.get("title", ""), container)
            form = QFormLayout(box)
            for control in group.get("controls", []):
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

    def set_source_text(self, control_id: str, text: str):
        binding = self.bindings.get(control_id)
        if binding is not None and binding.control["type"] == "text":
            binding.set_value(text)
