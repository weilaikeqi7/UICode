"""Dense, schema-driven control sections used by the side panels.

The schemas describe ~150 controls per product.  Rendering them one per row
(what the first generation did) turns every tab into a page of scrolling.  A
section here picks a layout by control type: buttons and checkboxes flow in a
grid, label/value pairs sit in two aligned columns, and long text dumps take a
full-width block at the end.
"""

from __future__ import annotations

from typing import Any, Callable, Iterable

from PySide6.QtCore import Qt
from PySide6.QtWidgets import (
    QFrame,
    QGridLayout,
    QLabel,
    QVBoxLayout,
    QWidget,
)

from .controls import ControlBinding, clean_label


def _make_bindings(controls: Iterable[dict[str, Any]],
                   on_action: Callable[[str], None],
                   on_value: Callable[[str, Any], None],
                   parent: QWidget,
                   store: dict[str, ControlBinding]) -> list[ControlBinding]:
    bindings = []
    for control in controls:
        binding = ControlBinding(control, on_action, on_value, parent)
        store[control["id"]] = binding
        bindings.append(binding)
    return bindings


class SectionCard(QFrame):
    """One titled card of controls."""

    def __init__(self, title: str, controls: list[dict[str, Any]],
                 on_action: Callable[[str], None],
                 on_value: Callable[[str, Any], None],
                 store: dict[str, ControlBinding],
                 columns: int = 2, description: str = "",
                 buttons_first: bool = False, parent=None):
        super().__init__(parent)
        self.setObjectName("Card")
        self.bindings: dict[str, ControlBinding] = {}
        outer = QVBoxLayout(self)
        outer.setContentsMargins(10, 8, 10, 10)
        outer.setSpacing(7)
        if title:
            label = QLabel(clean_label(title), self)
            label.setObjectName("CardTitle")
            label.setWordWrap(True)
            outer.addWidget(label)
        if description:
            desc_lbl = QLabel(str(description), self)
            desc_lbl.setObjectName("CardDesc")
            desc_lbl.setWordWrap(True)
            outer.addWidget(desc_lbl)
        bindings = _make_bindings(controls, on_action, on_value, self, store)
        self.bindings.update({binding.control_id: binding for binding in bindings})

        texts = [b for b in bindings if b.kind == "text"]
        buttons = [b for b in bindings if b.kind == "button"]
        primary_btns = [b for b in buttons if b.control.get("role") == "primary"]
        preset_btns = [b for b in buttons if b.control.get("role") == "preset"]
        normal_btns = [b for b in buttons if b.control.get("role") not in ("primary", "preset")]
        checks = [b for b in bindings if b.kind == "check"]
        rows = [b for b in bindings if b.kind not in ("text", "button", "check")]

        narrow = [b for b in rows if not b.is_wide()]
        wide = [b for b in rows if b.is_wide()]

        if buttons_first:
            if buttons:
                outer.addWidget(self._button_grid(buttons, columns))
            if checks:
                outer.addWidget(self._check_grid(checks, columns))
            if narrow:
                outer.addWidget(self._row_grid(narrow, columns))
            for binding in wide:
                outer.addWidget(self._wide_row(binding))
        else:
            # Parameter -> Action flow: inputs & checks first, then primary/normal send buttons, then preset scenarios
            if checks:
                outer.addWidget(self._check_grid(checks, columns))
            if narrow:
                outer.addWidget(self._row_grid(narrow, columns))
            for binding in wide:
                outer.addWidget(self._wide_row(binding))
            if primary_btns and not checks and not rows and normal_btns:
                outer.addWidget(self._button_grid(primary_btns + normal_btns, columns))
            else:
                if primary_btns:
                    p_cols = 1 if len(primary_btns) == 1 else columns
                    outer.addWidget(self._button_grid(primary_btns, p_cols))
                if normal_btns:
                    outer.addWidget(self._button_grid(normal_btns, columns))
            if preset_btns:
                if checks or rows or primary_btns or normal_btns:
                    divider = QFrame(self)
                    divider.setObjectName("CardDivider")
                    divider.setFrameShape(QFrame.HLine)
                    divider.setFixedHeight(1)
                    outer.addWidget(divider)
                    sub = QLabel("快捷一键场景（固定值）", self)
                    sub.setObjectName("SubSectionLabel")
                    outer.addWidget(sub)
                outer.addWidget(self._button_grid(preset_btns, columns))

        for binding in texts:
            label = QLabel(clean_label(binding.control.get("label", "")), self)
            label.setObjectName("Hint")
            label.setWordWrap(True)
            outer.addWidget(label)
            outer.addWidget(binding.widget, 1)

    # ------------------------------------------------------------------ layout
    def _button_grid(self, bindings: list[ControlBinding], columns: int) -> QWidget:
        holder = QWidget(self)
        grid = QGridLayout(holder)
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setHorizontalSpacing(6)
        grid.setVerticalSpacing(6)
        count = max(1, min(columns, len(bindings)))
        for index, binding in enumerate(bindings):
            grid.addWidget(binding.widget, index // count, index % count)
        for column in range(count):
            grid.setColumnStretch(column, 1)
        return holder

    def _check_grid(self, bindings: list[ControlBinding], columns: int) -> QWidget:
        holder = QWidget(self)
        grid = QGridLayout(holder)
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setHorizontalSpacing(10)
        grid.setVerticalSpacing(4)
        count = max(1, min(columns, len(bindings)))
        for index, binding in enumerate(bindings):
            grid.addWidget(binding.widget, index // count, index % count, Qt.AlignLeft | Qt.AlignVCenter)
        for column in range(count):
            grid.setColumnStretch(column, 1)
        return holder

    def _row_grid(self, bindings: list[ControlBinding], columns: int) -> QWidget:
        holder = QWidget(self)
        grid = QGridLayout(holder)
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setHorizontalSpacing(8)
        grid.setVerticalSpacing(5)
        count = max(1, min(columns, len(bindings)))
        for index, binding in enumerate(bindings):
            row, column = divmod(index, count)
            label = binding.label
            label.setAlignment(Qt.AlignLeft | Qt.AlignVCenter)
            grid.addWidget(label, row, column * 2)
            grid.addWidget(binding.inline_widget(), row, column * 2 + 1)
            grid.setColumnStretch(column * 2 + 1, 1)
        return holder

    def _wide_row(self, binding: ControlBinding) -> QWidget:
        holder = QWidget(self)
        layout = QVBoxLayout(holder)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.setSpacing(3)
        if binding.kind != "text":
            binding.label.setAlignment(Qt.AlignLeft | Qt.AlignVCenter)
            layout.addWidget(binding.label)
        layout.addWidget(binding.inline_widget())
        return holder


def button_pair_grid(controls: list[dict[str, Any]], columns: int,
                     on_action: Callable[[str], None],
                     on_value: Callable[[str, Any], None],
                     store: dict[str, ControlBinding],
                     parent: QWidget) -> QWidget:
    """Lay out a bare set of buttons that belong to no card (e.g. the D-pad)."""
    holder = QWidget(parent)
    grid = QGridLayout(holder)
    grid.setContentsMargins(0, 0, 0, 0)
    grid.setHorizontalSpacing(6)
    grid.setVerticalSpacing(6)
    for index, control in enumerate(controls):
        binding = ControlBinding(control, on_action, on_value, holder)
        store[control["id"]] = binding
        grid.addWidget(binding.widget, index // columns, index % columns)
    for column in range(columns):
        grid.setColumnStretch(column, 1)
    return holder
