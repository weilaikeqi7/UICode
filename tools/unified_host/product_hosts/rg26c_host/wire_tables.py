"""Compatibility shim re-exporting single-source registry_data."""

from __future__ import annotations

import os
import sys

_TOOLS_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
if _TOOLS_ROOT not in sys.path:
    sys.path.append(_TOOLS_ROOT)

from unified_host.core.registry_data import *  # noqa: F401,F403,E402
