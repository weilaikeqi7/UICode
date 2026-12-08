"""Registry of the 12 modular 9341 capability plugins."""

from __future__ import annotations

from .compass import CompassCapability
from .gnss import GnssCapability
from .ir_badpixel import IrBadPixelCapability
from .lrf import LrfCapability
from .osd_video import OsdVideoCapability
from .playback import PlaybackCapability
from .power_sd import PowerSdCapability
from .ptz import PtzCapability
from .reticle import ReticleCapability
from .selftest_dialogs import SelftestDialogsCapability
from .system_ui import SystemUiCapability
from .wireless import WirelessCapability

CAPABILITY_PLUGINS = (
    PowerSdCapability,
    OsdVideoCapability,
    SystemUiCapability,
    WirelessCapability,
    CompassCapability,
    GnssCapability,
    LrfCapability,
    PtzCapability,
    IrBadPixelCapability,
    ReticleCapability,
    PlaybackCapability,
    SelftestDialogsCapability,
)

CAPABILITY_REGISTRY = {cls.cap_id: cls for cls in CAPABILITY_PLUGINS}
CAPABILITY_ORDER = [cls.cap_id for cls in CAPABILITY_PLUGINS]
