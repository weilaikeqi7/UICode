"""ZK1756 geometry wrapper delegating to unified_host.core.geo_engine."""

from __future__ import annotations

import os
import sys

_TOOLS_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
if _TOOLS_ROOT not in sys.path:
    sys.path.append(_TOOLS_ROOT)

from unified_host.core.geo_engine import GeoAuditor, by_text, find, normalize_text  # noqa: E402

_AUDITOR = GeoAuditor("zk1756")
Node = _AUDITOR.Node
load = _AUDITOR.load
clipped_box = _AUDITOR.clipped_box
_clipped_box = clipped_box
invariants = _AUDITOR.invariants
diff_against_baseline = _AUDITOR.diff_against_baseline
baseline_list = _AUDITOR.baseline_list


def audit_geometry(dump, canvas_w=1024, canvas_h=768, fb_w=None, fb_h=None):
    return _AUDITOR.audit_geometry(dump, canvas_w=canvas_w, canvas_h=canvas_h, fb_w=fb_w, fb_h=fb_h)


def signature_map(dump):
    _roots, flat, _err = load(dump)
    return {n.path: n.signature() for n in flat}
