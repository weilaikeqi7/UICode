from __future__ import annotations

import sys

from .products import get_product


def gui_main(product: str | None = None) -> int:
    try:
        from PySide6.QtGui import QFontDatabase
        from PySide6.QtWidgets import QApplication
    except ImportError:
        print("PySide6 is required. Install tools/unified_host/requirements.txt first.", file=sys.stderr)
        return 2
    from .main_window import MainWindow

    app = QApplication.instance() or QApplication(sys.argv)
    app.setApplicationName("UnifiedBSHost")
    app.setOrganizationName("BSHostSuite")
    font = get_product("bs7535").fonts_dir / "MiSans-Regular.ttf"
    if font.is_file():
        QFontDatabase.addApplicationFont(str(font))
    window = MainWindow(product)
    window.show()
    return app.exec()
