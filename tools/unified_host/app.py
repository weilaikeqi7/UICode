from __future__ import annotations

import sys

from .products import get_product


def _load_fonts():
    """Register the product font family used by the console theme."""
    from PySide6.QtGui import QFontDatabase

    seen = set()
    for key in ("bs7535", "rg26c", "zk1756"):
        fonts_dir = get_product(key).fonts_dir
        if not fonts_dir.is_dir():
            continue
        for name in ("MiSans-Regular.ttf", "MiSans-Medium.ttf", "MiSans-Semibold.ttf"):
            path = fonts_dir / name
            if path.is_file() and str(path) not in seen:
                seen.add(str(path))
                QFontDatabase.addApplicationFont(str(path))


def gui_main(product: str | None = None) -> int:
    try:
        from PySide6.QtGui import QFont
        from PySide6.QtWidgets import QApplication
    except ImportError:
        print("PySide6 is required. Install tools/unified_host/requirements.txt first.", file=sys.stderr)
        return 2
    from .main_window import MainWindow
    from .theme import apply_theme

    app = QApplication.instance() or QApplication(sys.argv)
    app.setApplicationName("UnifiedBSHost")
    app.setOrganizationName("BSHostSuite")
    app.setApplicationDisplayName("UnifiedBSHost")
    _load_fonts()
    app.setFont(QFont("MiSans", 9))
    apply_theme(app)
    window = MainWindow(product)
    window.show()
    return app.exec()
