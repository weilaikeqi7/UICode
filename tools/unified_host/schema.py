"""Dynamic capability-driven schema synthesizer and typed control validator."""

from __future__ import annotations

from typing import Any, Iterator

from .capabilities import CAPABILITY_ORDER, CAPABILITY_REGISTRY
from .capabilities.base import ctrl
from .core.fault_injector import FAULT_SCENARIOS
from .core.twin import DeviceTwin
from .products import get_product

_ALLOWED_OPS = {
    "notify", "key", "menu", "delay", "model", "resource_paths", "response",
    "reticle_overall", "reticle_update", "bad_frame", "fault_scenario", "custom",
}
_ALLOWED_TYPES = {"button", "spin", "entry", "slider", "check", "select", "text"}


class SchemaError(ValueError):
    pass


def _build_launch_options(product) -> list[dict[str, Any]]:
    manifest = product.manifest
    launch = manifest.get("launch") or {}
    langs = manifest.get("languages") or [{"id": 0, "label": "中文"}]
    lang_opts = [{"value": int(l["id"]), "label": "%s: %s" % (l["id"], l["label"])} for l in langs]

    controls = [
        ctrl("start_and_connect", "button", "启动并连接 UI", keywords="启动 连接 start",
             action=[{"op": "custom", "name": "start_and_connect"}]),
        ctrl("connect_existing", "button", "连接已有端口", keywords="连接 端口 connect",
             action=[{"op": "custom", "name": "connect_existing"}]),
        ctrl("stop_simulator", "button", "断开并关闭 UI", keywords="断开 停止 stop",
             action=[{"op": "custom", "name": "stop_simulator"}]),
        ctrl("refresh_inspection", "button", "抓几何&状态", keywords="几何 状态 inspect",
             action=[{"op": "custom", "name": "refresh_inspection"}]),
        ctrl("port", "spin", "端口", default=int(product.default_port), min=1024, max=65535, step=1,
             keywords="端口 port"),
    ]

    resolutions = product.resolutions
    if len(resolutions) > 1 or product.key == "rg26c":
        res_opts = [
            {
                "value": int(r.get("id", i)),
                "label": str(r.get("label", "%dx%d" % (r["width"], r["height"]))),
                "canvas": [int(r["width"]), int(r["height"])],
                "framebuffer": [int(r.get("fb_width", r["width"])), int(r.get("fb_height", r["height"]))],
            }
            for i, r in enumerate(resolutions)
        ]
        controls.append(ctrl("canvas", "select", "画幅", default=int(res_opts[0]["value"]),
                             options=res_opts, keywords="分辨率 画幅 canvas"))

    controls.append(ctrl("language", "select", "启动语言",
                         default=int(launch.get("default_language", 0)),
                         options=lang_opts, keywords="语言 language"))
    controls.append(ctrl("first_screen", "select", "首屏",
                         default=int(launch.get("default_first_screen", 0)),
                         options=[{"value": 0, "label": "0: 主界面"}, {"value": 1, "label": "1: 开机自检"}],
                         keywords="首屏 自检 screen"))
    if launch.get("supports_playback_view", True):
        controls.append(ctrl("playback_view", "select", "回放视图",
                             default=int(launch.get("default_playback_view", 1)),
                             options=[{"value": 0, "label": "0: 列表"}, {"value": 1, "label": "1: 缩略图"}],
                             keywords="回放 视图 playback"))
    return controls


def _build_remote_controls(product) -> list[dict[str, Any]]:
    manifest = product.manifest
    inp = manifest.get("input") or {}
    launch = manifest.get("launch") or {}
    up_code = int(inp.get("up_code", 0))
    down_code = int(inp.get("down_code", 1))
    enter_code = int(inp.get("enter_code", 4))
    ev = int(inp.get("key_event", 1))

    controls = [
        ctrl("remote_open_menu", "button", "开菜单", keywords="菜单 menu",
             action=[{"op": "menu", "action": 1, "option": 0}]),
    ]
    esc_id = str(inp.get("esc_id") or "")
    if esc_id:
        controls.append(ctrl(
            esc_id, "button", str(inp.get("esc_label") or "返回"), keywords="返回 esc 关菜单",
            action=[{"op": "menu", "action": 0, "option": 0 if inp.get("has_esc", True) else 1}],
        ))
    close_all_id = str(inp.get("close_all_id") or "")
    if close_all_id and inp.get("has_close_all"):
        controls.append(ctrl(
            close_all_id, "button", str(inp.get("close_all_label") or "关全部菜单"), keywords="关全部菜单",
            action=[{"op": "menu", "action": 0, "option": 1}],
        ))

    controls.extend([
        ctrl("remote_up", "button", str(inp.get("up_label") or "▲ UP"), keywords="遥控 上移",
             action=[{"op": "key", "code": up_code, "in_menu": {"control": "in_menu"}, "event": ev}]),
        ctrl("remote_down", "button", str(inp.get("down_label") or "▼ DOWN"), keywords="遥控 下移",
             action=[{"op": "key", "code": down_code, "in_menu": {"control": "in_menu"}, "event": ev}]),
        ctrl("remote_enter", "button", str(inp.get("enter_label") or "⏎ ENTER"), keywords="遥控 确认",
             action=[{"op": "key", "code": enter_code, "in_menu": {"control": "in_menu"}, "event": ev}]),
    ])

    if launch.get("in_menu_widget") == "spin":
        controls.append(ctrl("in_menu", "spin", "inMenu=1", default=1, min=0, max=1, step=1, keywords="inMenu"))
    else:
        controls.append(ctrl("in_menu", "check", "inMenu=1", default=True, keywords="inMenu"))
    return controls


def _build_fault_group(product) -> dict[str, Any]:
    presets = product.manifest.get("presets") or []
    controls: list[dict[str, Any]] = []
    for preset in presets:
        pid = str(preset["id"])
        controls.append(ctrl(
            pid, "button", str(preset.get("label") or pid),
            note=str(preset.get("description") or ""),
            keywords="一键 情景 预设 " + pid,
            action=[{"op": "custom", "name": pid}],
        ))
    for sc in FAULT_SCENARIOS:
        sid = sc["id"]
        controls.append(ctrl(
            "fault_" + sid, "button", sc["title"], role="preset", note=sc["desc"],
            keywords="故障 注入 压测 边界 竞态 " + sc["title"] + " " + sid,
            action=[{"op": "fault_scenario", "scenario": sid}],
        ))
    for kind, label in (("unknown", "坏帧: 未知消息号"), ("truncated", "坏帧: 截断包"), ("concrete", "坏帧: 错 concreteMsgType")):
        controls.append(ctrl(
            "badframe_" + kind, "button", label, role="preset", keywords="坏帧 校验 故障",
            action=[{"op": "bad_frame", "kind": kind}],
        ))
    return {
        "id": "grp_scenarios_faults",
        "label": "一键情景剧本与故障注入压测",
        "description": "点击直接注入对应故障/边界场景（独立于其他卡片的表单参数）",
        "controls": controls,
    }


def build_schema(product_key: Any) -> dict[str, Any]:
    product = product_key if hasattr(product_key, "manifest") else get_product(product_key)
    twin = DeviceTwin(product, stdout_log=False)

    launch_options = _build_launch_options(product)
    policies = [
        ctrl("auto_reply", "check", "自动应答", default=True, policy="auto_reply", keywords="策略 自动应答"),
        ctrl("closed_loop", "check", "状态闭环联动", default=True, policy="closed_loop", keywords="策略 闭环"),
        ctrl("auto_refresh", "check", "操作后自动刷新画面/几何", default=True, keywords="刷新 几何"),
    ]
    result_options = [
        ctrl("result_code", "select", "应答 Result", default=0, policy="result_code",
             options=[{"value": 0, "label": "0: 成功"}, {"value": 1, "label": "1: 失败"}, {"value": 2, "label": "2: 忙/超时"}],
             keywords="应答 result 失败"),
    ]
    remote_controls = _build_remote_controls(product)
    view_controls = [
        ctrl("show_screen", "check", "实景帧", default=True),
        ctrl("show_wireframe", "check", "控件线框", default=False),
        ctrl("show_hidden", "check", "隐藏控件", default=False),
        ctrl("show_unclipped", "check", "未裁剪框", default=False),
        ctrl("tree_filter", "entry", "控件树过滤", default=""),
    ]
    log_controls = [
        ctrl("clear_logs", "button", "清空日志", action=[{"op": "custom", "name": "clear_logs"}]),
        ctrl("export_report", "button", "导出报告", action=[{"op": "custom", "name": "export_report"}]),
    ]

    tabs_by_id: dict[str, dict[str, Any]] = {}
    tab_order: list[str] = []

    def _tab(tid: str, tlabel: str) -> dict[str, Any]:
        if tid not in tabs_by_id:
            tabs_by_id[tid] = {"id": tid, "parity_id": tid, "label": tlabel, "groups": []}
            tab_order.append(tid)
        return tabs_by_id[tid]

    enabled = set(product.capabilities) or set(CAPABILITY_ORDER)
    for cap_id in CAPABILITY_ORDER:
        if cap_id not in enabled:
            continue
        plugin = twin.plugins.get(cap_id)
        if plugin is None:
            continue
        for grp in plugin.ui_groups():
            tab = _tab(grp.get("tab_id", "tab_" + cap_id), grp.get("tab_label", plugin.title))
            tab["groups"].append({
                "id": grp["id"],
                "label": grp["label"],
                "description": grp.get("description", ""),
                "keywords": grp.get("keywords", plugin.keywords),
                "controls": grp["controls"],
            })

    # Mount Scenario / Fault Injection group on the first tab
    first_tab_id = tab_order[0] if tab_order else "tab_power_osd"
    _tab(first_tab_id, "电源/显示")["groups"].append(_build_fault_group(product))

    schema = {
        "version": 2,
        "product": product.key,
        "title": product.title,
        "capabilities": list(product.capabilities),
        "resolutions": product.resolutions,
        "languages": product.languages,
        "launch_options": launch_options,
        "policies": policies,
        "result_options": result_options,
        "remote_controls": remote_controls,
        "status_controls": [],
        "view_controls": view_controls,
        "log_controls": log_controls,
        "left_tabs": [tabs_by_id[tid] for tid in tab_order],
        "defaults": {
            "battery_percent": int((product.manifest.get("defaults") or {}).get("state", {}).get("battery_percent", 86)),
        },
    }
    validate_schema(schema)
    return schema


def load_schema(product: str) -> dict[str, Any]:
    return build_schema(product)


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
    if not isinstance(product, str) or not product:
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
        if value not in allowed and isinstance(value, str):
            text = value.strip()
            for parser in (lambda s: int(s, 0), float):
                try:
                    parsed = parser(text)
                except ValueError:
                    continue
                if parsed in allowed:
                    value = parsed
                    break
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
