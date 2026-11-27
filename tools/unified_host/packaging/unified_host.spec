# -*- mode: python ; coding: utf-8 -*-
from pathlib import Path

_spec_dir = Path(SPECPATH).resolve()
_project_root = _spec_dir.parents[2]
_tools_root = _project_root / "tools"
_package_root = _tools_root / "unified_host"

a = Analysis(
    [str(_package_root / "launcher.py")],
    pathex=[str(_tools_root)],
    binaries=[],
    datas=[
        (str(_package_root / "schemas"), "unified_host/schemas"),
    ],
    hiddenimports=[],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
)
pyz = PYZ(a.pure)
exe = EXE(
    pyz,
    a.scripts,
    [],
    exclude_binaries=True,
    name="UnifiedBSHost",
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    console=False,
)
coll = COLLECT(
    exe,
    a.binaries,
    a.datas,
    strip=False,
    upx=True,
    name="UnifiedBSHost",
)
