"""Schema loading, validation and control-value resolution."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any, Iterator

from .products import get_product

_ALLOWED_OPS = {
    "notify", "key", "menu", "delay", "model", "resource_paths", "response",
    "reticle_overall", "reticle_update", "bad_frame", "custom",
}
_ALLOWED_TYPES = {"button", "spin", "entry", "slider", "check", "select", "text"}


class SchemaError(ValueError):
    pass


def schema_path(product: str) -> Path:
    return Path(__file__).resolve().parent / "schemas" / (product.lower() + ".json")


def load_schema(product: str) -> dict[str, Any]:
    product = product.lower()
    get_product(product)
    path = schema_path(product)
    with path.open("r", encoding="utf-8") as stream:
        schema = json.load(stream)
    validate_schema(schema)
    return schema


def iter_controls(schema: dict[str, Any]) -> Iterator[dict[str, Any]]:
    for key in ("launch_options", "policies", "result_options", "remote_controls",
                "status_controls", "view_controls", "log_controls"):
        for control in schema.get(key, []):
            yield control
    for tab in schema.get("left_tabs", []):
        for group in tab.get("groups", []):
            for control in group.get("controls", []):
                yield control
        for control in tab.get("controls", []):
            yield control
    for tab in list(schema.get("right_tabs", [])) + list(schema.get("view_tabs", [])):
        for group in tab.get("groups", []):
            for control in group.get("controls", []):
                yield control
        for control in tab.get("controls", []):
            yield control


def control_map(schema: dict[str, Any]) -> dict[str, dict[str, Any]]:
    return {control["id"]: control for control in iter_controls(schema)}


def initial_values(schema: dict[str, Any]) -> dict[str, Any]:
    values = dict(schema.get("defaults", {}))
    for control in iter_controls(schema):
        if "default" in control:
            values[control["id"]] = control["default"]
    return values


def _validate_steps(steps: Any, where: str):
    if not isinstance(steps, list):
        raise SchemaError("%s action must be an array" % where)
    for index, step in enumerate(steps):
        if not isinstance(step, dict) or step.get("op") not in _ALLOWED_OPS:
            raise SchemaError("%s action[%d] has invalid op" % (where, index))
        if step["op"] == "model" and not step.get("method"):
            raise SchemaError("%s action[%d] model step requires method" % (where, index))
        if step["op"] == "custom" and not step.get("name"):
            raise SchemaError("%s action[%d] custom step requires name" % (where, index))


def validate_schema(schema: dict[str, Any]):
    if not isinstance(schema, dict):
        raise SchemaError("schema must be an object")
    product = schema.get("product")
    if product not in ("bs7535", "rg26c", "zk1756"):
        raise SchemaError("invalid product")
    controls = list(iter_controls(schema))
    ids = [control.get("id") for control in controls]
    if any(not isinstance(control_id, str) or not control_id for control_id in ids):
        raise SchemaError("every control requires a non-empty string id")
    duplicates = sorted({control_id for control_id in ids if ids.count(control_id) > 1})
    if duplicates:
        raise SchemaError("duplicate control ids: %s" % ", ".join(duplicates))
    known = set(ids)

    def check_refs(value, where):
        if isinstance(value, dict):
            if set(value) == {"control"}:
                ref = value.get("control")
                if ref not in known:
                    raise SchemaError("%s references unknown control %r" % (where, ref))
            for key, item in value.items():
                check_refs(item, "%s.%s" % (where, key))
        elif isinstance(value, list):
            for index, item in enumerate(value):
                check_refs(item, "%s[%d]" % (where, index))

    for control in controls:
        control_id = control["id"]
        if control.get("type") not in _ALLOWED_TYPES:
            raise SchemaError("%s has invalid type %r" % (control_id, control.get("type")))
        if not control.get("label"):
            raise SchemaError("%s requires label" % control_id)
        if control.get("parity_id") != control_id:
            raise SchemaError("%s parity_id must equal id" % control_id)
        if control["type"] == "button":
            _validate_steps(control.get("action"), control_id)
            check_refs(control["action"], control_id)
        elif control["type"] == "select":
            options = control.get("options")
            if not isinstance(options, list) or not options:
                raise SchemaError("%s select requires options" % control_id)
            for option in options:
                if not isinstance(option, dict) or "value" not in option or "label" not in option:
                    raise SchemaError("%s has malformed select option" % control_id)


def resolve(value: Any, values: dict[str, Any]) -> Any:
    if isinstance(value, dict):
        if set(value) == {"control"}:
            control_id = value["control"]
            if control_id not in values:
                raise KeyError("unknown control value %r" % control_id)
            return values[control_id]
        return {key: resolve(item, values) for key, item in value.items()}
    if isinstance(value, list):
        return [resolve(item, values) for item in value]
    return value


def coerce_value(control: dict[str, Any], value: Any) -> Any:
    kind = control.get("type")
    if kind == "check":
        if isinstance(value, str):
            return value.strip().lower() in ("1", "true", "on", "yes")
        return bool(value)
    if kind in ("spin", "slider"):
        number = float(value)
        if control.get("min") is not None:
            number = max(float(control["min"]), number)
        if control.get("max") is not None:
            number = min(float(control["max"]), number)
        if float(number).is_integer() and isinstance(control.get("default"), int):
            return int(number)
        return number
    if kind == "select":
        allowed = {option["value"] for option in control.get("options", [])}
        if value not in allowed:
            raise ValueError("value %r is not an option for %s" % (value, control["id"]))
        return value
    if kind == "entry":
        default = control.get("default")
        if isinstance(default, int) and not isinstance(default, bool):
            if isinstance(value, bool):
                return int(value)
            if isinstance(value, int):
                return value
            text = str(value).strip()
            if text == "":
                raise ValueError("%s requires an integer" % control["id"])
            return int(text, 0) if text.lower().startswith(("0x", "-0x", "+0x")) else int(text)
        if isinstance(default, float):
            if isinstance(value, (int, float)) and not isinstance(value, bool):
                return float(value)
            text = str(value).strip()
            if text == "":
                raise ValueError("%s requires a number" % control["id"])
            return float(text)
    return value
