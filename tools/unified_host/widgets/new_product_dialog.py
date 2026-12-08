"""Zero-code Product #4+ onboarding wizard generating product.toml and hot-reloading."""

from __future__ import annotations

from PySide6.QtCore import Qt
from PySide6.QtWidgets import (
    QCheckBox,
    QComboBox,
    QDialog,
    QFormLayout,
    QGridLayout,
    QGroupBox,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QMessageBox,
    QPlainTextEdit,
    QPushButton,
    QSpinBox,
    QVBoxLayout,
)

from ..capabilities import CAPABILITY_ORDER, CAPABILITY_REGISTRY
from ..products import render_product_toml, write_product_manifest

_RES_PRESETS = {
    "1280x1024": [{"label": "1280x1024 (全屏 HUD)", "width": 1280, "height": 1024, "fb_width": 1280, "fb_height": 1024, "framed": False}],
    "1024x768": [{"label": "1024x768 (标准 4:3)", "width": 1024, "height": 768, "fb_width": 1024, "fb_height": 768, "framed": False}],
    "rg26c_dual": [
        {"label": "1024x768 (全屏 OSD)", "width": 1024, "height": 768, "fb_width": 1024, "fb_height": 768, "framed": False},
        {"label": "960x720 + 48px硬件条 (1280x720)", "width": 960, "height": 720, "fb_width": 1280, "fb_height": 720, "framed": True},
    ],
    "1920x1080": [{"label": "1920x1080 (全高清新一代)", "width": 1920, "height": 1080, "fb_width": 1920, "fb_height": 1080, "framed": False}],
}


class NewProductDialog(QDialog):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setWindowTitle("新增 9341 同协议产品 (零代码生成 product.toml)")
        self.resize(780, 620)
        self.created_product_id: str = ""

        root = QVBoxLayout(self)
        form = QFormLayout()
        self.pid_edit = QLineEdit("ht8800")
        self.title_edit = QLineEdit("HT8800")
        self.exe_edit = QLineEdit("ht8800UiAarch64V01c01Glibc.exe")
        self.port_spin = QSpinBox()
        self.port_spin.setRange(1024, 65535)
        self.port_spin.setValue(29361)

        self.res_combo = QComboBox()
        for k, label in (
            ("1920x1080", "1920×1080 (全高清新一代)"),
            ("1280x1024", "1280×1024 (类 BS7535)"),
            ("1024x768", "1024×768 (标准 4:3)"),
            ("rg26c_dual", "1024×768 + 960×720 硬件边框双画幅"),
        ):
            self.res_combo.addItem(label, k)

        self.key_combo = QComboBox()
        for k, label in (
            ("four_key", "4 键标准 (UP/DOWN/ENTER/ESC)"),
            ("three_key", "3 键无 ESC (类 RG26C)"),
            ("four_key_inverted", "4 键反向焦点 (类 ZK1756)"),
        ):
            self.key_combo.addItem(label, k)

        form.addRow("产品 ID (小写字母/数字):", self.pid_edit)
        form.addRow("显示标题:", self.title_edit)
        form.addRow("模拟器程序名:", self.exe_edit)
        form.addRow("默认宿主端口:", self.port_spin)
        form.addRow("画幅分辨率预设:", self.res_combo)
        form.addRow("物理按键方案:", self.key_combo)
        root.addLayout(form)

        lang_box = QGroupBox("支持语言包 (自动配置多语言矩阵)")
        lang_lay = QHBoxLayout(lang_box)
        self.lang_checks: list[tuple[dict, QCheckBox]] = []
        for lang in (
            {"code": "zh", "label": "中文", "rtl": False, "on": True},
            {"code": "en", "label": "English", "rtl": False, "on": True},
            {"code": "ru", "label": "Русский", "rtl": False, "on": True},
            {"code": "ar", "label": "العربية (RTL)", "rtl": True, "on": True},
            {"code": "es", "label": "Español", "rtl": False, "on": False},
        ):
            cb = QCheckBox(lang["label"])
            cb.setChecked(lang["on"])
            cb.toggled.connect(self._update_preview)
            lang_lay.addWidget(cb)
            self.lang_checks.append((lang, cb))
        root.addWidget(lang_box)

        cap_box = QGroupBox("挂载 9341 能力积木 (按需组合)")
        cap_grid = QGridLayout(cap_box)
        self.cap_checks: dict[str, QCheckBox] = {}
        for idx, cap_id in enumerate(CAPABILITY_ORDER):
            cls = CAPABILITY_REGISTRY[cap_id]
            cb = QCheckBox(cls.title)
            cb.setChecked(True)
            cb.toggled.connect(self._update_preview)
            cap_grid.addWidget(cb, idx // 4, idx % 4)
            self.cap_checks[cap_id] = cb
        root.addWidget(cap_box)

        root.addWidget(QLabel("实时生成的清单预览 (product.toml):"))
        self.preview = QPlainTextEdit()
        self.preview.setReadOnly(True)
        root.addWidget(self.preview, 1)

        btns = QHBoxLayout()
        btns.addStretch(1)
        cancel = QPushButton("取消")
        cancel.clicked.connect(self.reject)
        create_btn = QPushButton("保存并立即加载该产品")
        create_btn.setObjectName("start_and_connect")
        create_btn.clicked.connect(self._save)
        btns.addWidget(cancel)
        btns.addWidget(create_btn)
        root.addLayout(btns)

        for w in (self.pid_edit, self.title_edit, self.exe_edit):
            w.textChanged.connect(self._update_preview)
        self.port_spin.valueChanged.connect(self._update_preview)
        self.res_combo.currentIndexChanged.connect(self._update_preview)
        self.key_combo.currentIndexChanged.connect(self._update_preview)
        self._update_preview()

    def _build_toml(self) -> str:
        langs = [{"code": l["code"], "label": l["label"], "rtl": l["rtl"]}
                 for l, cb in self.lang_checks if cb.isChecked()] or [{"code": "zh", "label": "中文", "rtl": False}]
        caps = [cid for cid, cb in self.cap_checks.items() if cb.isChecked()] or ["power_sd", "system_ui"]
        return render_product_toml(
            product_id=self.pid_edit.text() or "new_prod",
            title=self.title_edit.text() or "NEW_PROD",
            simulator_exe=self.exe_edit.text() or "sim.exe",
            default_port=int(self.port_spin.value()),
            resolutions=_RES_PRESETS[self.res_combo.currentData()],
            key_scheme=self.key_combo.currentData(),
            languages=langs,
            capabilities=caps,
        )

    def _update_preview(self):
        self.preview.setPlainText(self._build_toml())

    def _save(self):
        pid = (self.pid_edit.text() or "").strip().lower()
        if not pid:
            QMessageBox.warning(self, "参数无效", "请填写产品 ID")
            return
        toml_text = self._build_toml()
        out_path = write_product_manifest(pid, toml_text)
        self.created_product_id = pid
        QMessageBox.information(self, "新产品已就绪", "已写入清单:\n%s\n\n无需重启软件即可直接使用。" % out_path)
        self.accept()
