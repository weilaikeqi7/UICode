"""Dark instrument-console theme for the UnifiedBSHost desktop tool.

The window is a bench instrument: a graphite chassis, inset panels, and a
single amber accent reserved for live state and primary actions.  Everything
is defined here so widgets never carry their own colour literals.
"""

from __future__ import annotations

BASE = "#0E1216"
PANEL = "#131A21"
CARD = "#1A2129"
CARD_ALT = "#1F2831"
INSET = "#121820"
BORDER = "#232C36"
BORDER_STRONG = "#33404D"
TEXT = "#D8DFE7"
TEXT_DIM = "#8C99A7"
TEXT_FAINT = "#5E6B79"
ACCENT = "#E8B65A"
ACCENT_DARK = "#161C22"
SUCCESS = "#4CC38A"
DANGER = "#E5534B"
INFO = "#5AA0E8"

FONT_FAMILY = "MiSans"
FONT_FALLBACKS = '"MiSans", "Microsoft YaHei UI", "Segoe UI", sans-serif'

QSS = """
QMainWindow, QDialog {
    background: #0E1216;
}
QWidget#Root {
    background: #0E1216;
}
QToolTip {
    background: #1A2129;
    color: #D8DFE7;
    border: 1px solid #33404D;
    padding: 4px 6px;
}

/* ---------------------------------------------------------------- framing */
QFrame#TopBar {
    background: #141B22;
    border-bottom: 1px solid #232C36;
}
QLabel#AppMark {
    color: #E8B65A;
    font-size: 11px;
    font-weight: 700;
}
QLabel#AppSub {
    color: #5E6B79;
    font-size: 11px;
}
QWidget#LeftPanel {
    background: #131A21;
    border-right: 1px solid #1E262F;
}
QWidget#RightPanel {
    background: #131A21;
    border-left: 1px solid #1E262F;
}
QFrame#Card {
    background: #1A2129;
    border: 1px solid #222B35;
    border-radius: 6px;
}
QLabel#CardTitle {
    color: #9AA7B4;
    font-size: 11px;
    font-weight: 600;
}
QLabel#CardDesc {
    color: #798796;
    font-size: 10px;
}
QLabel#SubSectionLabel {
    color: #7E8D9B;
    font-size: 10px;
    font-weight: 600;
}
QFrame#CardDivider {
    background: #25303B;
    border: none;
}
QLabel#Hint {
    color: #5E6B79;
    font-size: 11px;
}
QLabel#StatChip {
    background: #1A2129;
    border: 1px solid #232C36;
    border-radius: 9px;
    padding: 2px 10px;
    color: #8C99A7;
    font-size: 11px;
}

/* ---------------------------------------------------------------- buttons */
QPushButton {
    background: #212A34;
    border: 1px solid #303B47;
    border-radius: 4px;
    padding: 5px 10px;
    color: #D8DFE7;
    min-height: 16px;
}
QPushButton:hover {
    background: #28323D;
    border-color: #3E4B59;
}
QPushButton:pressed {
    background: #1A222B;
}
QPushButton:disabled {
    color: #52606D;
    background: #181E24;
    border-color: #242C35;
}
QPushButton[role="primary"] {
    background: #233344;
    border-color: #3E6084;
    color: #EBF4FF;
    font-weight: 600;
}
QPushButton[role="primary"]:hover {
    background: #2B4055;
    border-color: #5A86B5;
}
QPushButton[role="preset"] {
    background: #182028;
    border-color: #29333E;
    color: #BCC6D2;
}
QPushButton[role="preset"]:hover {
    background: #202A34;
    border-color: #3D4B5A;
}
QPushButton#start_and_connect, QPushButton#start_connect {
    background: #E8B65A;
    border-color: #E8B65A;
    color: #161C22;
    font-weight: 600;
}
QPushButton#start_and_connect:hover, QPushButton#start_connect:hover {
    background: #F0C573;
    border-color: #F0C573;
}
QPushButton#start_and_connect:pressed, QPushButton#start_connect:pressed {
    background: #D2A24B;
}
QPushButton#stop_simulator {
    color: #E5534B;
    border-color: #4A2B2B;
    background: #241A1C;
}
QPushButton#stop_simulator:hover {
    background: #2E1F22;
    border-color: #7A3B38;
}
QPushButton#remote_up, QPushButton#remote_down, QPushButton#remote_enter,
QPushButton#remote_open_menu, QPushButton#remote_esc, QPushButton#remote_escape,
QPushButton#remote_close_all_menus, QPushButton#remote_close_menu,
QPushButton#remote_close_all {
    background: #1C242D;
    border-color: #2C3743;
    padding: 4px 6px;
}
QPushButton#remote_enter {
    border-color: #4A3D22;
    color: #E8B65A;
}

/* ----------------------------------------------------------------- inputs */
QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit {
    background: #121820;
    border: 1px solid #2A343E;
    border-radius: 4px;
    padding: 3px 6px;
    color: #D8DFE7;
    min-height: 18px;
    selection-background-color: #E8B65A;
    selection-color: #101418;
}
QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover, QLineEdit:hover {
    border-color: #3C4A57;
}
QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QLineEdit:focus {
    border-color: #E8B65A;
}
QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QLineEdit:disabled {
    color: #52606D;
    background: #161C22;
}
QComboBox QAbstractItemView {
    background: #1A2129;
    border: 1px solid #33404D;
    selection-background-color: #2B3644;
    selection-color: #E8B65A;
    outline: 0;
}
QComboBox::drop-down {
    border: 0;
    width: 18px;
}
QPlainTextEdit, QTextEdit {
    background: #121820;
    border: 1px solid #232C36;
    border-radius: 4px;
    color: #C6D0DA;
    selection-background-color: #E8B65A;
    selection-color: #101418;
}

/* -------------------------------------------------------------- checkboxes */
QCheckBox {
    spacing: 7px;
    color: #C6D0DA;
}
QCheckBox::indicator {
    width: 14px;
    height: 14px;
    border: 1px solid #3A4652;
    border-radius: 3px;
    background: #121820;
}
QCheckBox::indicator:hover {
    border-color: #E8B65A;
}
QCheckBox::indicator:checked {
    background: #E8B65A;
    border-color: #E8B65A;
}
QCheckBox::indicator:disabled {
    border-color: #2A343E;
    background: #161C22;
}

/* ----------------------------------------------------------------- slider */
QSlider::groove:horizontal {
    height: 3px;
    background: #2A343E;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background: #E8B65A;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background: #E8B65A;
    width: 10px;
    height: 10px;
    margin: -4px 0;
    border-radius: 5px;
}
QSlider::handle:horizontal:hover {
    background: #F0C573;
}

/* ------------------------------------------------------------------- tabs */
QTabWidget::pane {
    border: 1px solid #1E262F;
    border-radius: 6px;
    background: #131A21;
    top: -1px;
}
QTabBar {
    background: transparent;
}
QTabBar::tab {
    background: transparent;
    color: #8C99A7;
    padding: 6px 11px;
    margin-right: 2px;
    border: 0;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:hover {
    color: #D8DFE7;
}
QTabBar::tab:selected {
    color: #E8B65A;
    border-bottom: 2px solid #E8B65A;
}
QTabBar::tab:disabled {
    color: #4A5561;
}

/* ------------------------------------------------------------------ trees */
QTreeWidget, QTreeView {
    background: #121820;
    alternate-background-color: #141B22;
    border: 1px solid #232C36;
    border-radius: 4px;
    gridline-color: #232C36;
    outline: 0;
}
QTreeWidget::item, QTreeView::item {
    padding: 2px 4px;
    border: 0;
}
QTreeWidget::item:selected, QTreeView::item:selected {
    background: #2B3644;
    color: #E8B65A;
}
QHeaderView::section {
    background: #1A2229;
    color: #8C99A7;
    border: 0;
    border-right: 1px solid #232C36;
    border-bottom: 1px solid #232C36;
    padding: 4px 6px;
}

/* -------------------------------------------------------------- scrollbars */
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #2E3A46;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover {
    background: #3E4D5C;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: #2E3A46;
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::handle:horizontal:hover {
    background: #3E4D5C;
}
QScrollBar::add-line, QScrollBar::sub-line {
    width: 0;
    height: 0;
}
QScrollBar::add-page, QScrollBar::sub-page {
    background: transparent;
}

/* --------------------------------------------------------------- splitters */
QSplitter::handle {
    background: #1A2129;
}
QSplitter::handle:horizontal {
    width: 2px;
}
QSplitter::handle:vertical {
    height: 2px;
}
QSplitter::handle:hover {
    background: #E8B65A;
}

/* ------------------------------------------------------------------ misc */
QScrollArea {
    background: transparent;
    border: 0;
}
QProgressBar {
    background: #121820;
    border: 1px solid #232C36;
    border-radius: 3px;
    text-align: center;
    color: #8C99A7;
    font-size: 11px;
}
QProgressBar::chunk {
    background: #E8B65A;
    border-radius: 2px;
}
QMenu {
    background: #1A2129;
    border: 1px solid #33404D;
    color: #D8DFE7;
}
QMenu::item:selected {
    background: #2B3644;
    color: #E8B65A;
}
"""


def apply_theme(app) -> None:
    """Install the Fusion style, a dark palette and the console stylesheet."""
    from PySide6.QtGui import QColor, QPalette

    app.setStyle("Fusion")
    palette = QPalette()
    palette.setColor(QPalette.Window, QColor(BASE))
    palette.setColor(QPalette.WindowText, QColor(TEXT))
    palette.setColor(QPalette.Base, QColor(INSET))
    palette.setColor(QPalette.AlternateBase, QColor(PANEL))
    palette.setColor(QPalette.Text, QColor(TEXT))
    palette.setColor(QPalette.Button, QColor("#212A34"))
    palette.setColor(QPalette.ButtonText, QColor(TEXT))
    palette.setColor(QPalette.BrightText, QColor(ACCENT))
    palette.setColor(QPalette.Highlight, QColor(ACCENT))
    palette.setColor(QPalette.HighlightedText, QColor(ACCENT_DARK))
    palette.setColor(QPalette.ToolTipBase, QColor(CARD))
    palette.setColor(QPalette.ToolTipText, QColor(TEXT))
    palette.setColor(QPalette.PlaceholderText, QColor(TEXT_FAINT))
    palette.setColor(QPalette.Link, QColor(INFO))
    for role in (QPalette.WindowText, QPalette.Text, QPalette.ButtonText):
        palette.setColor(QPalette.Disabled, role, QColor("#52606D"))
    app.setPalette(palette)
    app.setStyleSheet(QSS)
