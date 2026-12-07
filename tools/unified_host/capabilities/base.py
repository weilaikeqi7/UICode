"""Base classes and helpers for 9341 modular capability plugins."""

from __future__ import annotations

from typing import Any


def ctrl(
    cid: str,
    ctype: str,
    label: str,
    *,
    default: Any = None,
    keywords: str = "",
    **extra: Any,
) -> dict[str, Any]:
    """Construct a schema-compatible, typed UI control definition."""
    item: dict[str, Any] = {
        "id": cid,
        "parity_id": cid,
        "type": ctype,
        "label": label,
    }
    if default is not None:
        item["default"] = default
    if keywords:
        item["keywords"] = keywords
    item.update(extra)
    return item


class CapabilityPlugin:
    """One cohesive slice of the 9341 protocol + device twin state + UI."""

    cap_id: str = ""
    title: str = ""
    tab_id: str = ""
    tab_label: str = ""
    keywords: str = ""
    handled_requests: tuple[str, ...] = ()

    def __init__(self, twin):
        self.twin = twin
        self.manifest = twin.manifest

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        """Populate capability-owned state keys."""

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        """Mutate state on outbound UI request; return summary note if handled."""
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        """Send response (and optional closed-loop notifications). Return True if handled."""
        return False

    def tick(self, now: float) -> bool:
        """Optional periodic tick (300ms loop). Return True if notifications were pushed."""
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        """Return UI group definitions [{id, label, tab_id, tab_label, controls}] for schema synthesis."""
        return []
