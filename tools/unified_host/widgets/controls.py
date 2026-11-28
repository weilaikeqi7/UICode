"""Qt control factory driven by product schema entries."""

from __future__ import annotations

from typing import Any, Callable

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QCheckBox,
    QComboBox,
    QDoubleSpinBox,
    QFormLayout,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QPlainTextEdit,
    QPushButton,
    QSlider,
    QSpinBox,
    QVBoxLayout,
    QWidget,
)


class ControlBinding:
    def __init__(self, control: dict[str, Any], on_action: Callable[[str], None],
                 on_value: Callable[[str, Any], None], parent=None):
        self.control = control
        self.control_id = control["id"]
        self.on_action = on_action
        self.on_value = on_value
        self._syncing = False
        self.value_label = None
        kind = control["type"]
        step_text = str(control.get("step", 1))
        self._slider_decimals = len(step_text.partition(".")[2])
        self._slider_scale = 10 ** self._slider_decimals
        self.label = QLabel(control.get("label", self.control_id), parent)
        self.label.setObjectName(self.control_id + "_label")
        if control.get("note"):
            self.label.setToolTip(control["note"])
        if kind == "slider":
            self.value_label = QLabel(parent)
            self.value_label.setObjectName(self.control_id + "_value")
            self.value_label.setMinimumWidth(52)
            self.value_label.setAlignment(Qt.AlignRight | Qt.AlignVCenter)
        self.widget = self._create(kind, parent)
        if kind == "button":
            # Button text belongs to QPushButton.  Leaving this extra QLabel
            # visible puts every button caption at the parent's (0, 0), where
            # native Windows painting draws them over the section title.
            self.label.hide()
        self._sync(self._default())

    def _default(self):
        return self.control.get("default", "")

    def _create(self, kind, parent):
        if kind == "button":
            button = QPushButton(self.control.get("label", self.control_id), parent)
            button.setObjectName(self.control_id)
            button.clicked.connect(lambda _checked=False: self.on_action(self.control_id))
            return button
        if kind == "check":
            widget = QCheckBox(parent)
            widget.setObjectName(self.control_id)
            widget.toggled.connect(lambda value: self._changed(value))
            return widget
        if kind == "select":
            widget = QComboBox(parent)
            widget.setObjectName(self.control_id)
            for option in self.control.get("options", []):
                widget.addItem(str(option["label"]), option["value"])
            widget.currentIndexChanged.connect(lambda _index: self._changed(widget.currentData()))
            return widget
        if kind == "spin":
            is_float = isinstance(self._default(), float) or float(self.control.get("step", 1)) != 1.0
            cls = QDoubleSpinBox if is_float else QSpinBox
            widget = cls(parent)
            widget.setObjectName(self.control_id)
            widget.setRange(float(self.control.get("min", -2147483648)),
                            float(self.control.get("max", 2147483647)))
            widget.setSingleStep(float(self.control.get("step", 1)))
            if is_float:
                widget.setDecimals(max(2, len(str(self.control.get("step", 1)).partition(".")[2])))
            widget.valueChanged.connect(lambda value: self._changed(value))
            return widget
        if kind == "slider":
            widget = QSlider(Qt.Horizontal, parent)
            widget.setObjectName(self.control_id)
            scale = self._slider_scale
            widget.setRange(round(float(self.control.get("min", 0)) * scale),
                            round(float(self.control.get("max", 100)) * scale))
            widget.setSingleStep(max(1, round(float(self.control.get("step", 1)) * scale)))
            widget.valueChanged.connect(lambda value: self._changed(value / scale))
            widget.valueChanged.connect(lambda _value: self._update_slider_label())
            return widget
        if kind == "text":
            widget = QPlainTextEdit(parent)
            widget.setObjectName(self.control_id)
            widget.setReadOnly(True)
            widget.setMinimumHeight(90)
            return widget
        widget = QLineEdit(parent)
        widget.setObjectName(self.control_id)
        if self.control.get("readonly"):
            widget.setReadOnly(True)
        widget.editingFinished.connect(lambda: self._changed(widget.text()))
        widget.returnPressed.connect(lambda: self._changed(widget.text()))
        return widget

    def _changed(self, value):
        if not self._syncing:
            self.on_value(self.control_id, value)

    def _sync(self, value):
        self._syncing = True
        try:
            widget = self.widget
            kind = self.control["type"]
            if kind == "check":
                widget.setChecked(bool(value))
            elif kind == "select":
                index = widget.findData(value)
                if index < 0 and self.control.get("options"):
                    index = 0
                widget.setCurrentIndex(index)
            elif kind == "spin":
                widget.setValue(float(value))
            elif kind == "slider":
                widget.setSliderPosition(round(float(value) * self._slider_scale))
            elif kind == "text":
                widget.setPlainText("" if value is None else str(value))
            elif kind == "entry":
                widget.setText("" if value is None else str(value))
        finally:
            self._syncing = False

    def _update_slider_label(self):
        if self.value_label is None:
            return
        self.value_label.setText("%.*f" % (self._slider_decimals,
                                          float(self.widget.value()) / self._slider_scale))

    def set_value(self, value):
        self._sync(value)
        self._update_slider_label()

    def add_to_form(self, layout: QFormLayout):
        if self.control["type"] == "text":
            layout.addRow(self.label, self.widget)
        elif self.control["type"] == "button":
            layout.addRow(self.widget)
        elif self.control["type"] == "slider":
            row = QWidget()
            row_layout = QHBoxLayout(row)
            row_layout.setContentsMargins(0, 0, 0, 0)
            row_layout.addWidget(self.widget, 1)
            row_layout.addWidget(self.value_label)
            layout.addRow(self.label, row)
        else:
            layout.addRow(self.label, self.widget)
