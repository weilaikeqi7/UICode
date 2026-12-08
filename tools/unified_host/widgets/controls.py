"""Qt control factory driven by v2 synthesized capability schemas."""

from __future__ import annotations

from typing import Any, Callable

from PySide6.QtCore import QEvent, QObject, Qt
from PySide6.QtWidgets import (
    QAbstractSpinBox,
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
    QWidget,
)

SMALL_TYPES = ("button", "check")
NO_WHEEL_WIDGET_TYPES = (QComboBox, QAbstractSpinBox, QSlider)


class NoWheelFilter(QObject):
    """Block accidental mouse-wheel changes and let wheel events scroll parent containers."""

    def eventFilter(self, obj, event):
        if event.type() == QEvent.Wheel and isinstance(obj, NO_WHEEL_WIDGET_TYPES):
            event.ignore()
            return True
        return False


def disable_wheel_scroll(widget: QWidget) -> QWidget:
    """Disable wheel-based value stepping on combo boxes, spin boxes, and sliders."""
    widget.setFocusPolicy(Qt.StrongFocus)
    if not widget.property("_no_wheel_guard"):
        guard = NoWheelFilter(widget)
        widget.setProperty("_no_wheel_guard", guard)
        widget.installEventFilter(guard)
    return widget


def display_width(text: str) -> int:
    return sum(2 if ord(char) > 0x2E80 else 1 for char in str(text))


def clean_label(text: str) -> str:
    return str(text or "").strip().rstrip(":").strip()


class ControlBinding:
    def __init__(self, control: dict[str, Any], on_action: Callable[[str], None],
                 on_value: Callable[[str, Any], None], parent=None,
                 on_focus_change: Callable[[bool], None] | None = None):
        self.control = control
        self.control_id = control["id"]
        self.on_action = on_action
        self.on_value = on_value
        self.on_focus_change = on_focus_change
        self._syncing = False
        self.value_label = None
        kind = control["type"]
        step_text = str(control.get("step", 1))
        self._slider_decimals = len(step_text.partition(".")[2])
        self._slider_scale = 10 ** self._slider_decimals

        self.label = QLabel(clean_label(control.get("label", self.control_id)), parent)
        self.label.setObjectName(self.control_id + "_label")
        self.label.setWordWrap(False)
        if kind == "slider":
            self.value_label = QLabel(parent)
            self.value_label.setObjectName(self.control_id + "_value")
            self.value_label.setMinimumWidth(44)
            self.value_label.setAlignment(Qt.AlignRight | Qt.AlignVCenter)
        self.widget = self._create(kind, parent)
        if kind in ("button", "check", "text"):
            # Keep button/check/text orphan labels hidden so they never draw over headers.
            self.label.hide()
        note = control.get("note")
        if note:
            self.label.setToolTip(note)
            self.widget.setToolTip(note)
        self._sync(self._default())
        self._update_slider_label()

    def _default(self):
        return self.control.get("default", "")

    @property
    def kind(self) -> str:
        return self.control["type"]

    @property
    def searchable_text(self) -> str:
        return " ".join([
            str(self.control_id),
            str(self.control.get("label", "")),
            str(self.control.get("keywords", "")),
            str(self.control.get("note", "")),
        ]).lower()

    def is_wide(self) -> bool:
        if self.kind == "text":
            return True
        return display_width(clean_label(self.control.get("label", ""))) > 30

    def inline_widget(self) -> QWidget:
        if self.kind != "slider":
            return self.widget
        row = QWidget()
        row.setObjectName(self.control_id + "_row")
        layout = QHBoxLayout(row)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.setSpacing(8)
        layout.addWidget(self.widget, 1)
        layout.addWidget(self.value_label)
        return row

    def _create(self, kind, parent):
        if kind == "button":
            button = QPushButton(clean_label(self.control.get("label", self.control_id)), parent)
            button.setObjectName(self.control_id)
            role = self.control.get("role")
            if role:
                button.setProperty("role", str(role))
            button.setCursor(Qt.PointingHandCursor)
            button.clicked.connect(lambda _checked=False: self.on_action(self.control_id))
            return button
        if kind == "check":
            widget = QCheckBox(clean_label(self.control.get("label", self.control_id)), parent)
            widget.setObjectName(self.control_id)
            widget.toggled.connect(lambda value: self._changed(value))
            return widget
        if kind == "select":
            widget = QComboBox(parent)
            widget.setObjectName(self.control_id)
            for option in self.control.get("options", []):
                widget.addItem(str(option["label"]), option["value"])
            widget.currentIndexChanged.connect(lambda _index: self._changed(widget.currentData()))
            return disable_wheel_scroll(widget)
        if kind == "spin":
            is_float = isinstance(self._default(), float) or float(self.control.get("step", 1)) != 1.0
            cls = QDoubleSpinBox if is_float else QSpinBox
            widget = cls(parent)
            widget.setObjectName(self.control_id)
            if is_float:
                widget.setRange(float(self.control.get("min", -2147483648)),
                                float(self.control.get("max", 2147483647)))
                widget.setSingleStep(float(self.control.get("step", 1)))
                widget.setDecimals(max(2, len(str(self.control.get("step", 1)).partition(".")[2])))
            else:
                widget.setRange(int(self.control.get("min", -2147483648)),
                                int(self.control.get("max", 2147483647)))
                widget.setSingleStep(max(1, int(self.control.get("step", 1))))
            widget.valueChanged.connect(lambda value: self._changed(value))
            return disable_wheel_scroll(widget)
        if kind == "slider":
            widget = QSlider(Qt.Horizontal, parent)
            widget.setObjectName(self.control_id)
            scale = self._slider_scale
            widget.setRange(round(float(self.control.get("min", 0)) * scale),
                            round(float(self.control.get("max", 100)) * scale))
            widget.setSingleStep(max(1, round(float(self.control.get("step", 1)) * scale)))
            widget.valueChanged.connect(lambda value: self._changed(value / scale))
            widget.valueChanged.connect(lambda _value: self._update_slider_label())
            return disable_wheel_scroll(widget)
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
        if self.control_id == "wifi_password":
            widget.setEchoMode(QLineEdit.PasswordEchoOnEdit)
        widget.editingFinished.connect(lambda: self._changed(widget.text()))
        return widget

    def is_editing(self) -> bool:
        kind = self.control["type"]
        widget = self.widget
        if kind == "entry":
            return widget.hasFocus()
        if kind == "spin":
            line_edit = widget.lineEdit()
            return widget.hasFocus() or (line_edit is not None and line_edit.hasFocus())
        if kind == "select":
            view = widget.view()
            return widget.hasFocus() and view is not None and view.isVisible()
        if kind == "slider":
            return widget.isSliderDown()
        return False

    def flush(self) -> None:
        kind = self.control["type"]
        if kind == "entry":
            if self.widget.isModified():
                self._changed(self.widget.text())
        elif kind == "spin":
            self.widget.interpretText()

    def _changed(self, value):
        if not self._syncing:
            if self.control["type"] == "entry":
                self.widget.setModified(False)
            if self.control_id == "battery_percent":
                try:
                    raw = int(str(value).strip(), 0)
                    clamped = max(0, min(100, raw))
                    self.widget.setToolTip("下发 %d%% → UI 钳位 %d%%" % (raw, clamped))
                except Exception:
                    pass
            self.on_value(self.control_id, value)

    def _sync(self, value):
        self._syncing = True
        try:
            widget = self.widget
            kind = self.control["type"]
            if kind in ("spin", "slider") and value in (None, ""):
                return
            if kind == "check":
                widget.setChecked(bool(value))
            elif kind == "select":
                index = widget.findData(value)
                if index < 0 and self.control.get("options"):
                    index = 0
                widget.setCurrentIndex(index)
            elif kind == "spin":
                target = float(value) if isinstance(widget, QDoubleSpinBox) else round(float(value))
                if widget.value() != target:
                    widget.setValue(target)
            elif kind == "slider":
                pos = round(float(value) * self._slider_scale)
                if widget.sliderPosition() != pos:
                    widget.setSliderPosition(pos)
            elif kind == "text":
                text = "" if value is None else str(value)
                if widget.toPlainText() != text:
                    widget.setPlainText(text)
            elif kind == "entry":
                text = "" if value is None else str(value)
                if widget.text() != text:
                    widget.setText(text)
                widget.setModified(False)
        finally:
            self._syncing = False

    def _update_slider_label(self):
        if self.value_label is None:
            return
        self.value_label.setText("%.*f" % (self._slider_decimals,
                                          float(self.widget.value()) / self._slider_scale))

    def set_value(self, value, force: bool = False):
        if not force and self.is_editing():
            return
        self._sync(value)
        self._update_slider_label()

    def add_to_form(self, layout: QFormLayout):
        if self.control["type"] == "text":
            layout.addRow(self.label, self.widget)
        elif self.control["type"] == "button":
            layout.addRow(self.widget)
        elif self.control["type"] == "slider":
            layout.addRow(self.label, self.inline_widget())
        else:
            layout.addRow(self.label, self.widget)
