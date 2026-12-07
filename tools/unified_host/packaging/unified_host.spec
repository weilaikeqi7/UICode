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
        (str(_package_root / "products"), "unified_host/products"),
    ],
    hiddenimports=[
        "tomllib",
        "unified_host.core",
        "unified_host.core.registry_data",
        "unified_host.core.wire_codec",
        "unified_host.core.sim_transport",
        "unified_host.core.transport",
        "unified_host.core.geo_engine",
        "unified_host.core.fault_injector",
        "unified_host.core.twin",
        "unified_host.capabilities",
        "unified_host.capabilities.base",
        "unified_host.capabilities.power_sd",
        "unified_host.capabilities.system_ui",
        "unified_host.capabilities.osd_video",
        "unified_host.capabilities.wireless",
        "unified_host.capabilities.compass",
        "unified_host.capabilities.gnss",
        "unified_host.capabilities.lrf",
        "unified_host.capabilities.ptz",
        "unified_host.capabilities.ir_badpixel",
        "unified_host.capabilities.reticle",
        "unified_host.capabilities.playback",
        "unified_host.capabilities.selftest_dialogs",
    ],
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
