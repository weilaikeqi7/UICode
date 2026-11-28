"""Path resolution shared by source and frozen unified-host runs."""

from __future__ import annotations

import os
import sys
from pathlib import Path


def is_frozen() -> bool:
    return bool(getattr(sys, "frozen", False))


def source_root() -> Path:
    return Path(__file__).resolve().parents[2]


def tool_root() -> Path:
    return source_root() / "tools"


def app_root() -> Path:
    if is_frozen():
        return Path(sys.executable).resolve().parent
    return Path(__file__).resolve().parent


def internal_root() -> Path:
    if is_frozen():
        return Path(getattr(sys, "_MEIPASS", app_root() / "_internal")).resolve()
    return app_root()


def vendor_root() -> Path:
    if is_frozen():
        return internal_root() / "vendor"
    return app_root() / "product_hosts"


def data_root() -> Path:
    override = os.environ.get("UNIFIED_BS_HOST_DATA")
    if override:
        return Path(override).expanduser().resolve()
    base = os.environ.get("LOCALAPPDATA")
    if base:
        return Path(base) / "UnifiedBSHost"
    return Path.home() / ".unified_bs_host"


def ensure_data_root() -> Path:
    path = data_root()
    path.mkdir(parents=True, exist_ok=True)
    return path
