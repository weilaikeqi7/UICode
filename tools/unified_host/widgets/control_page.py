"""Product control pages rendered from a schema tab into compact cards."""

from __future__ import annotations

from typing import Any

from PySide6.QtCore import Signal
from PySide6.QtWidgets import QFrame, QScrollArea, QVBoxLayout, QWidget

from .controls import ControlBinding
from .sections import SectionCard


class ControlPage(QScrollArea):
    action_triggered = Signal(str)
    value_changed = Signal(str, object)

    def __init__(self, tab: dict[str, Any], parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.setFrameShape(QFrame.NoFrame)
        self.tab = tab
        self.bindings: dict[str, ControlBinding] = {}
        container = QWidget()
        layout = QVBoxLayout(container)
        layout.setContentsMargins(10, 10, 10, 10)
        layout.setSpacing(9)
        for group in tab.get("groups") or []:
            controls = group.get("controls") or []
            if not controls:
                continue
            layout.addWidget(SectionCard(group.get("label", group.get("title", "")),
                                         controls, self.action_triggered.emit,
                                         self.value_changed.emit, self.bindings,
                                         columns=2, description=group.get("description", ""),
                                         parent=container))
        # A tab may carry controls outside its groups; the first generation
        # dropped them whenever groups existed.
        loose = tab.get("controls") or []
        if loose:
            layout.addWidget(SectionCard(tab.get("label", tab.get("title", "")),
                                         loose, self.action_triggered.emit,
                                         self.value_changed.emit, self.bindings,
                                         columns=2, parent=container))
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
