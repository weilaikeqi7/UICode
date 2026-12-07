"""RG26C compatibility HostControllerModel delegating to unified_host.core.DeviceTwin."""

from __future__ import annotations

import os
import sys

_TOOLS_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
if _TOOLS_ROOT not in sys.path:
    sys.path.append(_TOOLS_ROOT)

from unified_host.capabilities.playback import make_default_media_library  # noqa: E402
from unified_host.core.registry_data import MSG_TO_NOTIFY_STRUCT, NOTIFY_STRUCT_TO_MSG, REQ_TO_RESPONSE_STRUCT  # noqa: E402
from unified_host.core.twin import DeviceTwin  # noqa: E402
from unified_host.products import get_product  # noqa: E402

_MANIFEST = get_product("rg26c").manifest
_COV = _MANIFEST.get("coverage") or {}

RG26C_SUBSCRIBED_NOTIFICATIONS = [
    (m, MSG_TO_NOTIFY_STRUCT.get(m, ""), m) for m in (_COV.get("notifications") or ())
]
RG26C_OUTBOUND_REQUESTS = list(_COV.get("requests") or ())
RG26C_SUBSCRIBED_RESPONSES = list(_COV.get("responses") or ())


class HostControllerModel(DeviceTwin):
    def __init__(self, sim=None, log_cb=None, stdout_log=True):
        super().__init__("rg26c", sim=sim, log_cb=log_cb, stdout_log=stdout_log)
