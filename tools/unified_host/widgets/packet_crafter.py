"""Schema-free Protocol Packet Crafter & Async Delay Interceptor widget."""

from __future__ import annotations

from typing import Any

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QCheckBox,
    QComboBox,
    QDoubleSpinBox,
    QFormLayout,
    QFrame,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QPushButton,
    QScrollArea,
    QSpinBox,
    QVBoxLayout,
    QWidget,
)

from ..core import registry_data
from ..core.wire_codec import PRIM_BOUNDS


class PacketCrafterTab(QScrollArea):
    """Crafts arbitrary 9341 Notifications/Responses & sets async delay rules."""

    send_packet_requested = Signal(dict)
    delay_rule_requested = Signal(dict)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setWidgetResizable(True)
        self.setFrameShape(QFrame.NoFrame)

        container = QWidget()
        root = QVBoxLayout(container)
        root.setContentsMargins(10, 10, 10, 10)
        root.setSpacing(10)

        # Card 1: Arbitrary C-Header Registry Packet Crafter
        craft_card = QFrame(container)
        craft_card.setObjectName("Card")
        c_lay = QVBoxLayout(craft_card)
        c_lay.setContentsMargins(10, 8, 10, 10)
        c_lay.setSpacing(8)
        title = QLabel("任意 9341 协议帧构建器 (C 头文件单源派生 · 40 通知 / 93 响应)", craft_card)
        title.setObjectName("CardTitle")
        c_lay.addWidget(title)

        top_row = QHBoxLayout()
        self.kind_combo = QComboBox(craft_card)
        self.kind_combo.addItem("通知 (0x02xxxxxx)", "notify")
        self.kind_combo.addItem("响应 (0x03xxxxxx)", "response")
        self.kind_combo.currentIndexChanged.connect(self._populate_messages)
        top_row.addWidget(self.kind_combo)

        self.msg_combo = QComboBox(craft_card)
        self.msg_combo.currentIndexChanged.connect(self._rebuild_fields)
        top_row.addWidget(self.msg_combo, 1)
        c_lay.addLayout(top_row)

        self.struct_hint = QLabel("", craft_card)
        self.struct_hint.setObjectName("Hint")
        c_lay.addWidget(self.struct_hint)

        self.fields_host = QWidget(craft_card)
        self.fields_form = QFormLayout(self.fields_host)
        self.fields_form.setContentsMargins(0, 4, 0, 4)
        self.fields_form.setSpacing(6)
        c_lay.addWidget(self.fields_host)

        opt_row = QHBoxLayout()
        self.allow_oob = QCheckBox("允许越界值注入 (关闭端侧钳位)", craft_card)
        self.allow_oob.setChecked(True)
        self.send_btn = QPushButton("发送该协议帧", craft_card)
        self.send_btn.setObjectName("start_and_connect")
        self.send_btn.clicked.connect(self._on_send)
        opt_row.addWidget(self.allow_oob, 1)
        opt_row.addWidget(self.send_btn)
        c_lay.addLayout(opt_row)
        root.addWidget(craft_card)

        # Card 2: Async Delay Interceptor (simulates race conditions)
        delay_card = QFrame(container)
        delay_card.setObjectName("Card")
        d_lay = QVBoxLayout(delay_card)
        d_lay.setContentsMargins(10, 8, 10, 10)
        d_lay.setSpacing(8)
        d_title = QLabel("异步延迟与竞态拦截器 (自动应答延迟注入)", delay_card)
        d_title.setObjectName("CardTitle")
        d_lay.addWidget(d_title)

        d_row = QHBoxLayout()
        self.delay_msg_combo = QComboBox(delay_card)
        for req_msg in sorted(registry_data.REQ_TO_RESPONSE_STRUCT):
            self.delay_msg_combo.addItem(req_msg, req_msg)
        idx = self.delay_msg_combo.findData("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST")
        if idx >= 0:
            self.delay_msg_combo.setCurrentIndex(idx)
        d_row.addWidget(self.delay_msg_combo, 1)

        self.delay_ms_spin = QSpinBox(delay_card)
        self.delay_ms_spin.setRange(0, 10000)
        self.delay_ms_spin.setSingleStep(50)
        self.delay_ms_spin.setValue(350)
        self.delay_ms_spin.setSuffix(" ms")
        d_row.addWidget(self.delay_ms_spin)
        d_lay.addLayout(d_row)

        d_btns = QHBoxLayout()
        apply_d = QPushButton("设置延迟规则", delay_card)
        apply_d.clicked.connect(lambda _c=False: self.delay_rule_requested.emit({
            "msg_name": self.delay_msg_combo.currentData(),
            "delay_ms": int(self.delay_ms_spin.value()),
        }))
        clear_d = QPushButton("清除该规则(0ms)", delay_card)
        clear_d.clicked.connect(lambda _c=False: self.delay_rule_requested.emit({
            "msg_name": self.delay_msg_combo.currentData(),
            "delay_ms": 0,
        }))
        d_btns.addWidget(apply_d, 1)
        d_btns.addWidget(clear_d)
        d_lay.addLayout(d_btns)

        self.delay_status = QLabel("当前无激活的异步延迟规则", delay_card)
        self.delay_status.setObjectName("Hint")
        self.delay_status.setWordWrap(True)
        d_lay.addWidget(self.delay_status)
        root.addWidget(delay_card)

        root.addStretch(1)
        self.setWidget(container)
        self._field_widgets: list[tuple[str, str, int, QWidget]] = []
        self._populate_messages()

    def _populate_messages(self):
        kind = self.kind_combo.currentData()
        self.msg_combo.blockSignals(True)
        self.msg_combo.clear()
        if kind == "notify":
            for msg_name, struct_name in sorted(registry_data.MSG_TO_NOTIFY_STRUCT.items()):
                if struct_name in ("UiNotificationResourcePathInfo", "UiNotificationReticleInfoUpdate"):
                    continue
                self.msg_combo.addItem("%s (%s)" % (msg_name, struct_name), (msg_name, struct_name))
        else:
            for msg_name, struct_name in sorted(registry_data.REQ_TO_RESPONSE_STRUCT.items()):
                if struct_name in ("UiResponseGetAppVersion", "UiResponseGetWifiInfo", "UiResponseGetMediaFileList"):
                    continue
                self.msg_combo.addItem("%s (%s)" % (msg_name, struct_name), (msg_name, struct_name))
        self.msg_combo.blockSignals(False)
        self._rebuild_fields()

    def _rebuild_fields(self):
        while self.fields_form.count():
            item = self.fields_form.takeAt(0)
            w = item.widget()
            if w is not None:
                w.deleteLater()
        self._field_widgets.clear()

        data = self.msg_combo.currentData()
        if not data:
            return
        _msg_name, struct_name = data
        meta = registry_data.STRUCTS.get(struct_name) or {}
        size = meta.get("size", "?")
        self.struct_hint.setText("结构体: %s (sizeof=%sB · %s)" % (struct_name, size, meta.get("source", "")))

        for fname, ctype, count in meta.get("fields", []):
            if fname == "header" or count < 0:
                continue
            if count > 1:
                w = QLineEdit("0" if ctype not in ("ROE_U8", "ROE_S8", "ROE_U16") else ",".join(["1"] * min(count, 7)))
                w.setToolTip("%s[%d] 逗号分隔整数" % (ctype, count))
            elif ctype in ("ROE_FLOAT", "ROE_DOUBLE", "float", "double", "ROE_F32", "ROE_F64"):
                w = QDoubleSpinBox()
                w.setRange(-1e9, 1e9)
                w.setDecimals(3)
            elif ctype in PRIM_BOUNDS:
                lo, hi = PRIM_BOUNDS[ctype]
                w = QSpinBox()
                w.setRange(max(-2147483648, lo), min(2147483647, hi))
                w.setToolTip("%s (%d..%d)" % (ctype, lo, hi))
            else:
                w = QLineEdit("0")
            lbl = "%s (%s)" % (fname, ctype if count == 1 else "%s[%d]" % (ctype, count))
            self.fields_form.addRow(lbl, w)
            self._field_widgets.append((fname, ctype, count, w))

    def _on_send(self):
        data = self.msg_combo.currentData()
        if not data:
            return
        msg_name, struct_name = data
        fields: dict[str, Any] = {}
        for fname, _ctype, count, w in self._field_widgets:
            if isinstance(w, (QSpinBox, QDoubleSpinBox)):
                fields[fname] = w.value()
            elif count > 1:
                parts = [p.strip() for p in w.text().split(",") if p.strip()]
                fields[fname] = [int(p, 0) for p in parts[:count]]
            else:
                fields[fname] = int(w.text().strip() or "0", 0)
        self.send_packet_requested.emit({
            "kind": self.kind_combo.currentData(),
            "msg_name": msg_name,
            "struct_name": struct_name,
            "fields": fields,
            "allow_oob": self.allow_oob.isChecked(),
        })

    def update_delay_rules(self, rules: dict[str, int]):
        if not rules:
            self.delay_status.setText("当前无激活的异步延迟规则")
            return
        summary = " · ".join("%s=%dms" % (k, v) for k, v in sorted(rules.items()))
        self.delay_status.setText("已启用规则: " + summary)
