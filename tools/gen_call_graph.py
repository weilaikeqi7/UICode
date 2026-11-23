#!/usr/bin/env python3
"""从 ui/ 源码实时解析全部 C 函数、注释与调用/回调关系，生成 docs/call-graph.html。

覆盖范围：
  1. ui/**/*.c 中全部真实 C 函数定义（保留精确行号与函数上方紧邻中文注释摘要）
  2. ui/ipc/client/request_list.h 中 X-Macro 展开生成的 93 个 ui_ipc_send_* 请求入口
  3. 四类调用边：
     - call  ：函数体内的直接函数调用（按同文件 -> 同产品+共享层作用域消歧，零跨产品串边）
     - event ：lv_obj_add_event_cb / lv_timer_create / lv_indev_set_read_cb / open_cb
     - ipc   ：dispatcher.c 分发宏/case + 三产品 *_ipc_bridge.c 订阅表双向打通
     - hook  ：pthread_create / ui_i18n_add_listener / ui_clock_timer_start /
               transport set_tx & observer / s_validators / product_descriptor / sim_hooks

用法：python tools/gen_call_graph.py
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
UI_DIR = REPO / "ui"
REQ_LIST_H = UI_DIR / "ipc/client/request_list.h"
DISPATCHER_C = UI_DIR / "ipc/dispatch/dispatcher.c"
OUT_HTML = REPO / "docs/call-graph.html"

C_KEYWORDS = {
    "if", "for", "while", "switch", "else", "do", "return", "sizeof",
    "typeof", "alignof", "_Alignof", "defined", "case", "default",
}

COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
STRING_RE = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
FN_DEF_RE = re.compile(
    r"^(?P<sig>(?:static\s+|inline\s+|extern\s+|const\s+|unsigned\s+|signed\s+|struct\s+|enum\s+)*"
    r"[A-Za-z_][A-Za-z0-9_]*[\s\*]+(?:\*\s*)?"
    r"(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*\((?P<params>[^;{}]*)\))\s*\{",
    re.M,
)

SECTION_RE = re.compile(r"^/\* ---- (.+?) ---- \*/$")
REQ_ENTRY_RE = re.compile(r"^UI_REQ(_EMPTY|_VAR)?\((.*)\)$")
REQ_KIND_MAP = {None: "FIXED", "_EMPTY": "EMPTY", "_VAR": "VAR"}

PRODUCTS = ("zk1756", "bs7535", "rg26c")
SHARED_LAYERS = {"app", "base", "ipc", "kit"}


def _blank_keep_nl(text: str) -> str:
    return re.sub(r"[^\n]", " ", text)


def strip_comments_keep_lines(src: str) -> str:
    return COMMENT_RE.sub(lambda m: _blank_keep_nl(m.group(0)), src)


def strip_strings_keep_lines(code: str) -> str:
    # 等长替换字符串内部字符（保留首尾引号占位与换行），保证所有下标与原文件逐字节对齐
    return STRING_RE.sub(
        lambda m: m.group(0)[0] + _blank_keep_nl(m.group(0)[1:-1]) + m.group(0)[-1],
        code,
    )


def classify_file(rel: str) -> tuple[str, str]:
    parts = rel.split("/")
    if parts[1] == "products":
        layer = parts[2]
        submod = parts[3] if len(parts) > 4 else "descriptor"
    else:
        layer = parts[1]
        submod = parts[2] if len(parts) > 3 else "core"
    return layer, submod


def clean_comment_block(raw_lines: list[str]) -> str:
    cleaned = []
    for line in raw_lines:
        s = line.strip()
        if s.startswith("/*"):
            s = s[2:]
        if s.endswith("*/"):
            s = s[:-2]
        s = s.lstrip("*").lstrip("/").strip()
        if s:
            cleaned.append(s)
    text = " ".join(cleaned)
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) > 180:
        text = text[:177] + "..."
    return text


def extract_preceding_doc(orig_lines: list[str], def_line_1based: int) -> str:
    idx = def_line_1based - 2
    if idx < 0:
        return ""
    if orig_lines[idx].strip() == "":
        idx -= 1
    if idx < 0:
        return ""

    s = orig_lines[idx].strip()
    if s.startswith("//"):
        block = []
        while idx >= 0 and orig_lines[idx].strip().startswith("//"):
            block.append(orig_lines[idx])
            idx -= 1
        block.reverse()
        return clean_comment_block(block)

    if s.endswith("*/") or "/*" in s:
        block = []
        while idx >= 0:
            cur = orig_lines[idx]
            cur_s = cur.strip()
            block.append(cur)
            if "/*" in cur:
                break
            if cur_s == "" or cur_s.startswith("#") or cur_s == "}":
                return ""
            idx -= 1
        block.reverse()
        return clean_comment_block(block)

    return ""


def find_matching_brace(code_nostr: str, open_pos: int) -> int:
    depth = 0
    n = len(code_nostr)
    for pos in range(open_pos, n):
        ch = code_nostr[pos]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return pos
    return n - 1


def parse_c_functions() -> tuple[list[dict], dict[str, dict], dict[str, str]]:
    nodes: list[dict] = []
    by_id: dict[str, dict] = {}
    file_raw: dict[str, str] = {}
    file_stripped: dict[str, str] = {}

    c_files = sorted(list(UI_DIR.rglob("*.c")) + list(UI_DIR.rglob("*.h")))
    for path in c_files:
        is_header = path.suffix == ".h"
        rel = path.relative_to(REPO).as_posix()
        raw = path.read_text(encoding="utf-8")
        orig_lines = raw.splitlines()
        no_cmt = strip_comments_keep_lines(raw)
        no_str = strip_strings_keep_lines(no_cmt)
        if not is_header:
            file_raw[rel] = raw
            file_stripped[rel] = no_str
        layer, submod = classify_file(rel)

        for m in FN_DEF_RE.finditer(no_cmt):
            name = m.group("name")
            if name in C_KEYWORDS:
                continue
            sig_raw = re.sub(r"\s+", " ", m.group("sig")).strip()
            if is_header and "inline" not in sig_raw:
                continue
            name_line = no_cmt[: m.start("name")].count("\n") + 1
            open_pos = m.end() - 1
            close_pos = find_matching_brace(no_str, open_pos)
            end_line = no_cmt[:close_pos].count("\n") + 1
            body = no_str[open_pos : close_pos + 1]
            doc = extract_preceding_doc(orig_lines, no_cmt[: m.start()].count("\n") + 1)

            nid = f"{rel}::{name}"
            if nid in by_id:
                nid = f"{rel}::{name}@{name_line}"
            node = {
                "id": nid,
                "name": name,
                "file": rel,
                "line": name_line,
                "end_line": end_line,
                "layer": layer,
                "submod": submod,
                "static": sig_raw.startswith("static ") or " static " in sig_raw,
                "sig": sig_raw,
                "doc": doc,
                "_body": body,
                "_body_start_line": no_cmt[:open_pos].count("\n") + 1,
            }
            nodes.append(node)
            by_id[nid] = node

    return nodes, by_id, file_stripped


def parse_request_macros(nodes: list[dict], by_id: dict[str, dict]) -> list[dict]:
    reqs = []
    sec = ""
    text = REQ_LIST_H.read_text(encoding="utf-8")
    for no, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        ms = SECTION_RE.match(s)
        if ms:
            sec = ms.group(1)
            continue
        me = REQ_ENTRY_RE.match(s)
        if not me:
            continue
        kind = REQ_KIND_MAP[me.group(1)]
        args = [a.strip() for a in me.group(2).split(",")]
        if kind == "FIXED":
            snake, pascal, msg, flags, payload = args[:5]
            sig = f"ROE_S32 ui_ipc_send_{snake}(const {payload} * req)"
        elif kind == "EMPTY":
            snake, pascal, msg = args[:3]
            flags, payload = "0", "void"
            sig = f"ROE_S32 ui_ipc_send_{snake}(void)"
        else:
            snake, pascal, msg = args[:3]
            flags, payload = "0", "const char *"
            sig = f"ROE_S32 ui_ipc_send_{snake}(const char * filename)"

        fn_name = f"ui_ipc_send_{snake}"
        rel = "ui/ipc/client/request_list.h"
        nid = f"{rel}::{fn_name}"
        if kind in ("FIXED", "EMPTY"):
            node = {
                "id": nid,
                "name": fn_name,
                "file": rel,
                "line": no,
                "end_line": no,
                "layer": "ipc",
                "submod": "client",
                "static": False,
                "sig": sig,
                "doc": f"[X-Macro 生成 / {sec}] 发送 {msg} 请求（{kind}，payload={payload}）",
                "msg": msg,
                "_body": "",
                "_body_start_line": no,
            }
            nodes.append(node)
            by_id[nid] = node
        else:
            # VAR 函数实体在 client.c 中，这里补充关联 msg 字段与说明
            c_nid = f"ui/ipc/client/client.c::{fn_name}"
            if c_nid in by_id:
                by_id[c_nid]["msg"] = msg
                if not by_id[c_nid]["doc"]:
                    by_id[c_nid]["doc"] = f"[{sec}] 发送 {msg} 变长文件名请求"

        reqs.append({
            "sec": sec,
            "kind": kind,
            "snake": snake,
            "pascal": pascal,
            "msg": msg,
            "flags": flags,
            "payload": payload,
            "fn": fn_name,
            "line": no,
        })
    return reqs


def build_symbol_index(nodes: list[dict]) -> tuple[dict, dict, dict]:
    by_file_name: dict[tuple[str, str], dict] = {}
    public_by_layer_name: dict[tuple[str, str], list[dict]] = {}
    all_by_name: dict[str, list[dict]] = {}

    for n in nodes:
        by_file_name[(n["file"], n["name"])] = n
        all_by_name.setdefault(n["name"], []).append(n)
        if not n["static"]:
            public_by_layer_name.setdefault((n["layer"], n["name"]), []).append(n)

    return by_file_name, public_by_layer_name, all_by_name


def resolve_targets(
    name: str,
    caller: dict,
    by_file_name: dict,
    public_by_layer_name: dict,
) -> list[dict]:
    # 1. 同一文件优先（包含 static）
    local = by_file_name.get((caller["file"], name))
    if local is not None:
        return [local]

    # 2. 链接期多态：app/ 调用 ui_product_get_descriptor 可解析至 3 个产品实现
    if name == "ui_product_get_descriptor" and caller["layer"] == "app":
        res = []
        for p in PRODUCTS:
            res.extend(public_by_layer_name.get((p, name), []))
        return res

    # 3. 作用域内可见的函数：同产品 + 共享层（含头文件 static inline）
    clayer = caller["layer"]
    if clayer in PRODUCTS:
        same_prod = public_by_layer_name.get((clayer, name), [])
        if same_prod:
            return [same_prod[0]]
        for hnode in by_file_name.values():
            if hnode["file"].endswith(".h") and hnode["layer"] == clayer and hnode["name"] == name:
                return [hnode]

    for sl in ("ipc", "kit", "base", "app"):
        shared = public_by_layer_name.get((sl, name), [])
        if shared:
            return [shared[0]]

    return []


def extract_dispatcher_map() -> tuple[dict[tuple[str, str], str], list[dict]]:
    """从 dispatcher.c 提取 (notify/response, slot) -> MSG_4_* 映射与总清单。"""
    src = strip_comments_keep_lines(DISPATCHER_C.read_text(encoding="utf-8"))
    slot_to_msg: dict[tuple[str, str], str] = {}
    all_slots: list[dict] = []

    def parse_section(fn_name: str, kind: str) -> None:
        m_fn = re.search(rf"\b{fn_name}\s*\([^)]*\)\s*\{{", src)
        if not m_fn:
            return
        start = m_fn.end() - 1
        end = find_matching_brace(src, start)
        block = src[start : end + 1]

        # 按出现顺序收集宏和手工 case
        pos_items = []
        macro_pat = r"DISPATCH_NOTIFY_FIXED" if kind == "notify" else r"DISPATCH_RESP_U8"
        for mm in re.finditer(
            rf"{macro_pat}\(\s*(MSG_4_[A-Z0-9_]+)\s*,\s*\w+\s*,\s*(on_\w+)\s*\)", block
        ):
            pos_items.append((mm.start(), mm.group(1), mm.group(2)))

        for cm in re.finditer(r"case\s+(MSG_4_[A-Z0-9_]+)\s*:\s*\{", block):
            c_open = cm.end() - 1
            c_close = find_matching_brace(block, c_open)
            c_body = block[c_open : c_close + 1]
            sm = re.search(rf"s_handlers\.{kind}\.(on_\w+)", c_body)
            if sm:
                pos_items.append((cm.start(), cm.group(1), sm.group(1)))

        pos_items.sort(key=lambda x: x[0])
        for _, msg, slot in pos_items:
            slot_to_msg[(kind, slot)] = msg
            all_slots.append({"kind": kind, "msg": msg, "slot": slot})

    parse_section("dispatch_notification", "notify")
    parse_section("dispatch_response", "response")
    return slot_to_msg, all_slots


def extract_all_edges(
    nodes: list[dict],
    by_id: dict[str, dict],
    reqs: list[dict],
    file_stripped: dict[str, str],
) -> tuple[list[list], list[dict]]:
    by_file_name, public_by_layer_name, _ = build_symbol_index(nodes)
    slot_to_msg, all_ipc_slots = extract_dispatcher_map()
    id_to_idx = {n["id"]: idx for idx, n in enumerate(nodes)}

    edge_map: dict[tuple[int, int, str, str], int] = {}

    def add_edge(src_id: str, dst_id: str, line: int, kind: str, label: str = "") -> None:
        si = id_to_idx.get(src_id)
        di = id_to_idx.get(dst_id)
        if si is None or di is None:
            return
        key = (si, di, kind, label)
        if key not in edge_map or line < edge_map[key]:
            edge_map[key] = line

    # 1. 函数体扫描：直接调用 call / LVGL event / pthread / i18n / clock / transport
    call_re = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
    ev_cb_re = re.compile(
        r"lv_obj_add_event_cb\s*\([^,]+,\s*([A-Za-z_][A-Za-z0-9_]*)\s*,\s*([^,]+)"
    )
    timer_cb_re = re.compile(r"lv_timer_create\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*,")
    indev_cb_re = re.compile(
        r"lv_indev_set_read_cb\s*\([^,]+,\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)"
    )
    opencb_re = re.compile(r"(?:->|\.)open_cb\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*;")
    pthread_re = re.compile(
        r"pthread_create\s*\([^,]+,\s*[^,]+,\s*([A-Za-z_][A-Za-z0-9_]*)\s*,"
    )
    i18n_listen_re = re.compile(
        r"ui_i18n_add_listener\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*,"
    )
    clock_start_re = re.compile(
        r"ui_clock_timer_start\s*\([^,]+,\s*[^,]+,\s*([A-Za-z_][A-Za-z0-9_]*)\s*,"
    )
    tx_set_re = re.compile(
        r"ui_ipc_transport_set_tx\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*,"
    )
    obs_set_re = re.compile(
        r"ui_ipc_sim_set_tx_observer\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*,"
    )

    for caller in nodes:
        body = caller["_body"]
        if not body:
            continue
        base_line = caller["_body_start_line"]

        # 1a. 直接调用 call
        for m in call_re.finditer(body):
            callee_name = m.group(1)
            if callee_name in C_KEYWORDS:
                continue
            call_line = base_line + body[: m.start()].count("\n")
            targets = resolve_targets(callee_name, caller, by_file_name, public_by_layer_name)
            for tgt in targets:
                if callee_name == "ui_product_get_descriptor" and caller["layer"] == "app":
                    add_edge(caller["id"], tgt["id"], call_line, "hook", "链接期多态")
                else:
                    add_edge(caller["id"], tgt["id"], call_line, "call", "")

        # 1b. LVGL 事件/定时器/输入/FS 回调 event
        for m in ev_cb_re.finditer(body):
            cb_name = m.group(1)
            ev_code = re.sub(r"\s+", "", m.group(2))
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(cb_name, caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "event", ev_code)

        for m in timer_cb_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "event", "lv_timer")

        for m in indev_cb_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "event", "indev_read")

        for m in opencb_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "event", "lv_fs_open")

        # 1c. hook：线程 / 观察者 / 时钟 / 传输
        for m in pthread_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "hook", "pthread")

        for m in i18n_listen_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "hook", "注册观察者")
                add_edge(
                    "ui/kit/i18n.c::ui_i18n_notify_listeners",
                    tgt["id"],
                    ln,
                    "hook",
                    "语言热切换",
                )

        for m in clock_start_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "hook", "注册时钟")
                add_edge(
                    "ui/kit/clock_timer.c::timer_trampoline",
                    tgt["id"],
                    ln,
                    "hook",
                    "周期触发",
                )

        for m in tx_set_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "hook", "注册TX")
                add_edge(
                    "ui/ipc/transport/sim_transport.c::ui_ipc_transport_send",
                    tgt["id"],
                    ln,
                    "hook",
                    "传输发送",
                )

        for m in obs_set_re.finditer(body):
            ln = base_line + body[: m.start()].count("\n")
            for tgt in resolve_targets(m.group(1), caller, by_file_name, public_by_layer_name):
                add_edge(caller["id"], tgt["id"], ln, "hook", "注册环回")
                add_edge(
                    "ui/ipc/transport/sim_transport.c::sim_tx_handler",
                    tgt["id"],
                    ln,
                    "hook",
                    "环回观测",
                )

    # 2. X-Macro 请求入口 -> client.c 公共发送管线 & 5 条业务校验器
    for r in reqs:
        if r["kind"] in ("FIXED", "EMPTY"):
            add_edge(
                f"ui/ipc/client/request_list.h::{r['fn']}",
                "ui/ipc/client/client.c::ui_ipc_request",
                r["line"],
                "call",
                "X-Macro 转发",
            )
        if r["flags"] != "0":
            vname = f"ui_ipc_validate_{r['snake']}"
            add_edge(
                "ui/ipc/client/client.c::ui_ipc_request",
                f"ui/ipc/client/request_validators.c::{vname}",
                96,
                "hook",
                f"校验 {r['pascal']}",
            )

    # 3. 三产品 *_ipc_bridge.c 订阅表 -> dispatcher 与 bridge_init 双向连线 + 对照矩阵
    bridge_files = {
        "zk1756": ("ui/products/zk1756/ipc/zk_ipc_bridge.c", "zk_ipc_bridge_init"),
        "bs7535": ("ui/products/bs7535/ipc/bs_ipc_bridge.c", "bs_ipc_bridge_init"),
        "rg26c": ("ui/products/rg26c/ipc/rg_ipc_bridge.c", "rg_ipc_bridge_init"),
    }
    product_subs: dict[str, dict[tuple[str, str], dict]] = {p: {} for p in PRODUCTS}

    for prod, (bpath, init_fn) in bridge_files.items():
        bsrc = file_stripped[bpath]
        init_node_id = f"{bpath}::{init_fn}"
        init_node = by_id[init_node_id]
        body = init_node["_body"]
        base_line = init_node["_body_start_line"]

        for hm in re.finditer(
            r"h\.(notify|response)\.(on_\w+)\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", body
        ):
            ch_kind, slot, cb_name = hm.group(1), hm.group(2), hm.group(3)
            ln = base_line + body[: hm.start()].count("\n")
            msg = slot_to_msg.get((ch_kind, slot), slot)
            cb_id = f"{bpath}::{cb_name}"
            disp_id = (
                "ui/ipc/dispatch/dispatcher.c::dispatch_notification"
                if ch_kind == "notify"
                else "ui/ipc/dispatch/dispatcher.c::dispatch_response"
            )
            add_edge(init_node_id, cb_id, ln, "ipc", f"订阅 {msg}")
            add_edge(disp_id, cb_id, ln, "ipc", msg)
            product_subs[prod][(ch_kind, slot)] = {
                "cb_id": cb_id,
                "cb_name": cb_name,
                "line": ln,
            }

    ipc_matrix = []
    for s in all_ipc_slots:
        key = (s["kind"], s["slot"])
        zk_sub = product_subs["zk1756"].get(key)
        bs_sub = product_subs["bs7535"].get(key)
        rg_sub = product_subs["rg26c"].get(key)
        if not (zk_sub or bs_sub or rg_sub):
            continue
        ipc_matrix.append({
            "kind": s["kind"],
            "msg": s["msg"],
            "slot": s["slot"],
            "zk": zk_sub,
            "bs": bs_sub,
            "rg": rg_sub,
        })

    # 4. 三产品 product_descriptor & sim_hooks 多态回调连线
    for prod in PRODUCTS:
        dpath = f"ui/products/{prod}/product_descriptor.c"
        dsrc = file_stripped[dpath]
        dm = re.search(r"ui_product_descriptor_t\s+k_\w+_desc\s*=\s*\{(.*?)\};", dsrc, re.S)
        if dm:
            dblock = dm.group(1)
            dline = dsrc[: dm.start()].count("\n") + 1
            for field in ("init", "on_ipc_ready", "deinit"):
                fm = re.search(rf"\.{field}\s*=\s*([A-Za-z_][A-Za-z0-9_]*)", dblock)
                if fm and fm.group(1) != "NULL":
                    tgt_id = f"{dpath}::{fm.group(1)}"
                    if field == "init":
                        add_edge("ui/app/linux_main.c::main", tgt_id, dline, "hook", "desc->init")
                        add_edge("ui/app/sim_main.c::main", tgt_id, dline, "hook", "desc->init")
                    elif field == "on_ipc_ready":
                        add_edge(
                            "ui/app/runtime_linux.c::ui_thread_main",
                            tgt_id,
                            dline,
                            "hook",
                            "desc->on_ipc_ready",
                        )
                        add_edge(
                            "ui/app/sim_main.c::main",
                            tgt_id,
                            dline,
                            "hook",
                            "desc->on_ipc_ready",
                        )
                    elif field == "deinit":
                        add_edge("ui/app/linux_main.c::main", tgt_id, dline, "hook", "desc->deinit")
                        add_edge("ui/app/sim_main.c::main", tgt_id, dline, "hook", "desc->deinit")

        prefix = "zk" if prod == "zk1756" else ("bs" if prod == "bs7535" else "rg")
        spath = f"ui/products/{prod}/sim/{prefix}_sim.c"
        ssrc = file_stripped[spath]
        sm = re.search(r"ui_sim_hooks_t\s+k_\w+_sim_hooks\s*=\s*\{(.*?)\};", ssrc, re.S)
        if sm:
            sblock = sm.group(1)
            sline = ssrc[: sm.start()].count("\n") + 1
            for field in ("on_sim_start", "on_sim_mock", "on_sim_keys_done", "on_sim_key_click"):
                fm = re.search(rf"\.{field}\s*=\s*([A-Za-z_][A-Za-z0-9_]*)", sblock)
                if fm and fm.group(1) != "NULL":
                    tgt_id = f"{spath}::{fm.group(1)}"
                    caller_id = (
                        "ui/app/sim_main.c::sim_button_click_cb"
                        if field == "on_sim_key_click"
                        else "ui/app/sim_main.c::main"
                    )
                    add_edge(caller_id, tgt_id, sline, "hook", f"sim->{field}")

    edges = [
        [si, di, ln, kind, label]
        for (si, di, kind, label), ln in sorted(
            edge_map.items(), key=lambda kv: (kv[0][0], kv[1], kv[0][1])
        )
    ]
    return edges, ipc_matrix


def serialize_graph(nodes: list[dict], edges: list[list], ipc_matrix: list[dict]) -> dict:
    clean_nodes = []
    for n in nodes:
        obj = {
            "id": n["id"],
            "name": n["name"],
            "file": n["file"],
            "line": n["line"],
            "end": n["end_line"],
            "layer": n["layer"],
            "sub": n["submod"],
            "st": 1 if n["static"] else 0,
            "sig": n["sig"],
            "doc": n["doc"],
        }
        if "msg" in n:
            obj["msg"] = n["msg"]
        clean_nodes.append(obj)

    return {
        "nodes": clean_nodes,
        "edges": edges,
        "ipc_matrix": ipc_matrix,
    }


def validate_html_links(html: str, by_id: dict[str, dict]) -> None:
    refs = set(
        r for r in re.findall(r'data-fn="([^"]+)"', html)
        if "esc(" not in r and "' +" not in r
    )
    missing = sorted(r for r in refs if r not in by_id)
    if missing:
        raise AssertionError(
            "Found unresolved data-fn references in template:\n  " + "\n  ".join(missing)
        )


def main() -> int:
    nodes, by_id, file_stripped = parse_c_functions()
    reqs = parse_request_macros(nodes, by_id)
    edges, ipc_matrix = extract_all_edges(nodes, by_id, reqs, file_stripped)

    c_files_count = len(file_stripped)
    total_nodes = len(nodes)
    total_edges = len(edges)
    zk_subs = sum(1 for row in ipc_matrix if row["zk"] is not None)
    rg_subs = sum(1 for row in ipc_matrix if row["rg"] is not None)

    stats_html = "".join(
        f'<div class="stat"><b>{val}</b><span>{lbl}</span></div>'
        for val, lbl in (
            (c_files_count, "ui/ .c 源文件"),
            (total_nodes, "全仓函数节点（含 93 X-Macro）"),
            (total_edges, "调用 / 回调边"),
            (f"{zk_subs} / {rg_subs}", "ZK·BS / RG 订阅 IPC"),
        )
    )

    payload = serialize_graph(nodes, edges, ipc_matrix)
    json_str = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).replace(
        "</", "<\\/"
    )

    page = (
        TEMPLATE.replace("/*__GRAPH_DATA__*/", json_str)
        .replace("<!--__STATS__-->", stats_html)
    )
    validate_html_links(page, by_id)

    OUT_HTML.parent.mkdir(parents=True, exist_ok=True)
    OUT_HTML.write_text(page, encoding="utf-8")

    print(
        f"Generated {OUT_HTML.relative_to(REPO)}: "
        f"{c_files_count} files, {total_nodes} nodes, {total_edges} edges, "
        f"IPC subs zk={zk_subs} rg={rg_subs}, {len(page.encode('utf-8'))} bytes"
    )
    return 0


TEMPLATE = r"""<!DOCTYPE html>
<html lang="zh-CN" data-theme="light">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>UICode 函数调用关系全景图谱 · 对照源码阅读指南</title>
<style>
:root{--bg:#f5f7fb;--surface:#ffffff;--surface2:#eef1f7;--ink:#141922;--muted:#657085;--line:#e2e7ef;--accent:#3f5ae8;--accent-soft:#e8ecfd;--teal:#0f9d8f;--teal-soft:#e2f6f3;--amber:#b9761a;--amber-soft:#fdf2e2;--rose:#c34a44;--rose-soft:#fdecea;--vio:#7048c8;--vio-soft:#efe9fc;--code-bg:#10141c;--code-ink:#dbe3f1;--radius:14px;--shadow:0 1px 2px rgba(16,24,40,.05),0 10px 30px -18px rgba(16,24,40,.35);--mono:'JetBrains Mono','SFMono-Regular',Consolas,'Liberation Mono',Menlo,monospace}
[data-theme=dark]{--bg:#0c1016;--surface:#141a23;--surface2:#1b2330;--ink:#e9edf5;--muted:#98a3b6;--line:#232c3b;--accent:#8aa0ff;--accent-soft:#1b2440;--teal:#43d7c1;--teal-soft:#10322e;--amber:#e0a45c;--amber-soft:#33260f;--rose:#f08b84;--rose-soft:#3a1d1c;--vio:#bfa2ff;--vio-soft:#261d40;--code-bg:#0a0e14;--code-ink:#d7e0ef;--shadow:0 1px 2px rgba(0,0,0,.3),0 12px 32px -18px rgba(0,0,0,.8)}
*{box-sizing:border-box}
html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.72 -apple-system,BlinkMacSystemFont,'Segoe UI','PingFang SC','Microsoft YaHei',system-ui,sans-serif;transition:background .25s,color .25s}
#progress{position:fixed;top:0;left:0;height:3px;width:0;background:linear-gradient(90deg,var(--accent),var(--teal));z-index:99;transition:width .1s linear}
.theme-btn{position:fixed;right:20px;bottom:20px;z-index:98;width:44px;height:44px;border-radius:50%;border:1px solid var(--line);background:var(--surface);color:var(--ink);box-shadow:var(--shadow);cursor:pointer;font-size:18px;line-height:1;display:grid;place-items:center}
.theme-btn:hover{border-color:var(--accent)}
.shell{display:grid;grid-template-columns:252px minmax(0,1fr);gap:0;max-width:1460px;margin:0 auto}

.toc{position:sticky;top:0;align-self:start;height:100vh;overflow-y:auto;padding:28px 16px 36px 24px;border-right:1px solid var(--line)}
.toc .brand{font-weight:700;font-size:15px;letter-spacing:.02em;display:flex;gap:8px;align-items:center}
.toc .brand i{width:9px;height:9px;border-radius:3px;background:var(--accent);display:inline-block}
.toc .sub{color:var(--muted);font-size:12px;margin:4px 0 18px}
.toc a{display:block;text-decoration:none;color:var(--muted);font-size:13px;padding:5px 10px;border-radius:8px;border-left:2px solid transparent;transition:.15s}
.toc a:hover{color:var(--ink);background:var(--surface2)}
.toc a.active{color:var(--accent);background:var(--accent-soft);border-left-color:var(--accent);font-weight:600}
.toc .rel-docs{margin-top:22px;padding-top:16px;border-top:1px solid var(--line)}
.toc .rel-docs .lbl{font-size:11px;color:var(--muted);letter-spacing:.06em;text-transform:uppercase;margin-bottom:8px;padding-left:10px}
.toc .rel-docs a{font-size:12.5px;padding:4px 10px}

main{padding:40px 44px 110px;min-width:0}

.hero{padding:6px 0 28px;border-bottom:1px solid var(--line);margin-bottom:36px}
.hero .eyebrow{font-size:12px;letter-spacing:.14em;text-transform:uppercase;color:var(--accent);font-weight:700}
.hero h1{font-size:36px;line-height:1.2;margin:10px 0 12px;letter-spacing:-.01em}
.hero h1 em{font-style:normal;background:linear-gradient(90deg,var(--accent),var(--teal));-webkit-background-clip:text;background-clip:text;color:transparent}
.hero p.lede{color:var(--muted);max-width:72ch;margin:0 0 18px;font-size:15px}
.chips{display:flex;flex-wrap:wrap;gap:8px}
.chip{font-size:12px;color:var(--muted);background:var(--surface);border:1px solid var(--line);padding:4px 10px;border-radius:999px;font-family:var(--mono);text-decoration:none}
a.chip:hover{border-color:var(--accent);color:var(--accent)}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:12px;margin-top:22px}
.stat{background:var(--surface);border:1px solid var(--line);border-radius:12px;padding:13px 16px;box-shadow:var(--shadow)}
.stat b{display:block;font-size:22px;line-height:1.25;font-variant-numeric:tabular-nums}
.stat span{font-size:12px;color:var(--muted)}

.roadmap{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:12px;margin-top:20px}
.road-card{background:var(--surface);border:1px solid var(--line);border-radius:12px;padding:14px 16px;box-shadow:var(--shadow)}
.road-card .step-n{font-family:var(--mono);font-size:11px;font-weight:700;color:var(--teal);background:var(--teal-soft);padding:2px 8px;border-radius:6px;display:inline-block;margin-bottom:6px}
.road-card b{display:block;font-size:14px;margin-bottom:4px}
.road-card p{margin:0;font-size:12.5px;color:var(--muted);line-height:1.55}

section{margin:0 0 54px;scroll-margin-top:24px}
h2{font-size:22px;margin:0 0 8px;display:flex;align-items:center;gap:12px;letter-spacing:-.01em}
h2 .no{font-family:var(--mono);font-size:12px;color:var(--accent);background:var(--accent-soft);border-radius:8px;padding:2px 9px;letter-spacing:.04em}
h3{font-size:15.5px;margin:24px 0 10px}
p{margin:0 0 12px}
.muted{color:var(--muted)}
.hint{color:var(--muted);font-size:13px}

.card{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);padding:18px 20px;box-shadow:var(--shadow)}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:16px}
.grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:14px}

.tabs{display:flex;gap:6px;margin:12px 0 0;flex-wrap:wrap}
.tabs button{border:1px solid var(--line);background:var(--surface);color:var(--muted);padding:6px 14px;border-radius:999px;font-size:12.5px;cursor:pointer;font-family:inherit;transition:.15s}
.tabs button:hover{border-color:var(--accent);color:var(--ink)}
.tabs button.on{background:var(--accent);border-color:var(--accent);color:#fff;font-weight:600}
.tabpanel{display:none;margin-top:14px}.tabpanel.on{display:block}

.steps{list-style:none;padding:0;margin:14px 0 4px;counter-reset:s}
.steps>li{position:relative;padding:0 0 18px 46px;counter-increment:s}
.steps>li:before{content:counter(s);position:absolute;left:0;top:2px;width:30px;height:30px;border-radius:9px;background:var(--accent-soft);color:var(--accent);font-family:var(--mono);font-size:12.5px;font-weight:700;display:grid;place-items:center;border:1px solid var(--line)}
.steps>li:not(:last-child):after{content:'';position:absolute;left:14px;top:35px;bottom:2px;width:1px;background:var(--line)}
.steps .st{font-weight:650;font-size:14.2px;display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:3px}
.steps .desc{font-size:13px;color:var(--muted);margin:0}

.who{font-family:var(--mono);font-size:10.5px;letter-spacing:.03em;padding:1px 7px;border-radius:999px;border:1px solid var(--line);color:var(--muted);font-weight:600}
.who.ui{color:var(--accent);border-color:var(--accent);background:var(--accent-soft)}
.who.rx{color:var(--teal);border-color:var(--teal);background:var(--teal-soft)}
.who.fw{color:var(--amber);border-color:var(--amber);background:var(--amber-soft)}
.who.hk{color:var(--vio);border-color:var(--vio);background:var(--vio-soft)}

.fn-link{display:inline-flex;align-items:center;gap:4px;font-family:var(--mono);font-size:12px;padding:1px 8px;border-radius:6px;border:1px solid var(--line);background:var(--surface2);color:var(--accent);cursor:pointer;transition:.12s;vertical-align:baseline;text-decoration:none}
.fn-link:hover{background:var(--accent);color:#fff;border-color:var(--accent)}

.chain-box{display:flex;flex-wrap:wrap;align-items:center;gap:8px;padding:12px 14px;border-radius:10px;background:var(--surface2);border:1px solid var(--line);margin:10px 0}
.chain-arr{color:var(--muted);font-family:var(--mono);font-size:12px;font-weight:700}

.note{border-left:3px solid var(--accent);background:var(--surface);border-radius:0 10px 10px 0;padding:11px 15px;margin:14px 0;font-size:13.4px}
.note.warn{border-left-color:var(--amber);background:linear-gradient(90deg,var(--amber-soft),var(--surface) 60%)}
.note.ok{border-left-color:var(--teal);background:linear-gradient(90deg,var(--teal-soft),var(--surface) 60%)}
.note b{display:block;font-size:11.5px;letter-spacing:.05em;text-transform:uppercase;color:var(--muted);margin-bottom:2px}

table{width:100%;border-collapse:collapse;margin:12px 0 18px;font-size:13px;background:var(--surface);border:1px solid var(--line);border-radius:12px;overflow:hidden}
th,td{text-align:left;padding:8px 12px;border-bottom:1px solid var(--line);vertical-align:top}
th{background:var(--surface2);font-size:11.5px;letter-spacing:.03em;color:var(--muted);font-weight:650}
tr:last-child td{border-bottom:none}
td code,th code,p code{font-family:var(--mono);font-size:12px;background:var(--surface2);padding:1px 5px;border-radius:5px}

/* Edge badges */
.eb{display:inline-block;font-family:var(--mono);font-size:10.5px;font-weight:600;padding:1px 6px;border-radius:5px;white-space:nowrap}
.eb.call{background:var(--accent-soft);color:var(--accent)}
.eb.event{background:var(--teal-soft);color:var(--teal)}
.eb.ipc{background:var(--amber-soft);color:var(--amber)}
.eb.hook{background:var(--vio-soft);color:var(--vio)}
.lb{display:inline-block;font-family:var(--mono);font-size:10.5px;font-weight:600;padding:1px 6px;border-radius:5px;border:1px solid var(--line);color:var(--muted);background:var(--surface2)}

/* 08 Explorer */
.exp-controls{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);padding:14px 16px;box-shadow:var(--shadow);margin-bottom:14px;display:flex;flex-direction:column;gap:10px}
.exp-row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.scope-lbl{font-size:12px;font-weight:650;color:var(--muted);margin-right:4px}
.seg-btns{display:flex;gap:4px;flex-wrap:wrap}
.seg-btns button{border:1px solid var(--line);background:var(--surface2);color:var(--muted);padding:5px 11px;border-radius:8px;font-size:12px;cursor:pointer;font-family:inherit;transition:.12s}
.seg-btns button.on{background:var(--accent);border-color:var(--accent);color:#fff;font-weight:600}
.exp-input{flex:1;min-width:220px;background:var(--bg);border:1px solid var(--line);border-radius:8px;color:var(--ink);font-family:var(--mono);font-size:12.8px;padding:7px 11px;outline:none}
.exp-input:focus{border-color:var(--accent)}
.exp-select{background:var(--bg);border:1px solid var(--line);border-radius:8px;color:var(--ink);font-family:var(--mono);font-size:12px;padding:7px 10px;max-width:310px;outline:none}

.exp-shell{display:grid;grid-template-columns:340px minmax(0,1fr);gap:14px;align-items:start}
.exp-list{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);box-shadow:var(--shadow);height:690px;overflow-y:auto;padding:8px}
.exp-list .empty{padding:36px 16px;text-align:center;color:var(--muted);font-size:13px}
.fgrp{margin-bottom:4px}
.fgrp-hd{display:flex;justify-content:space-between;align-items:center;padding:6px 8px;border-radius:7px;cursor:pointer;font-family:var(--mono);font-size:11.5px;font-weight:650;color:var(--ink);background:var(--surface2)}
.fgrp-hd:hover{color:var(--accent)}
.fgrp-hd span.cnt{color:var(--muted);font-weight:500}
.fgrp-items{padding:3px 0 3px 6px}
.fitem{display:flex;justify-content:space-between;align-items:center;gap:6px;padding:4px 8px;border-radius:6px;cursor:pointer;font-family:var(--mono);font-size:11.8px;color:var(--ink);margin:1px 0}
.fitem:hover{background:var(--surface2)}
.fitem.on{background:var(--accent-soft);color:var(--accent);font-weight:600}
.fitem .fnm{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.fitem .deg{font-size:10.5px;color:var(--muted);flex-shrink:0}

.exp-detail{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);box-shadow:var(--shadow);min-height:690px;padding:18px 20px;display:flex;flex-direction:column;gap:14px}
.nav-bar{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap;padding-bottom:10px;border-bottom:1px solid var(--line)}
.nav-hist{display:flex;gap:6px;align-items:center}
.btn-sm{border:1px solid var(--line);background:var(--surface2);color:var(--ink);font-size:12px;padding:4px 10px;border-radius:7px;cursor:pointer;font-family:inherit}
.btn-sm:hover:not(:disabled){border-color:var(--accent);color:var(--accent)}
.btn-sm:disabled{opacity:.45;cursor:not-allowed}

.fn-card{background:var(--surface2);border:1px solid var(--line);border-radius:10px;padding:14px 16px}
.fn-card .top{display:flex;justify-content:space-between;align-items:flex-start;gap:10px;flex-wrap:wrap}
.fn-card h3{margin:0;font-family:var(--mono);font-size:17px;color:var(--ink);word-break:break-all}
.fn-card .meta{display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin-top:6px;font-family:var(--mono);font-size:11.5px;color:var(--muted)}
.fn-card pre.sig{margin:10px 0 8px;padding:8px 10px;border-radius:7px;background:var(--code-bg);color:var(--code-ink);font-family:var(--mono);font-size:12px;overflow-x:auto;white-space:pre-wrap;word-break:break-all}
.fn-card .doc{font-size:13px;color:var(--ink);margin:0}

.rel-cols{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.rel-pane{border:1px solid var(--line);border-radius:10px;overflow:hidden;background:var(--bg)}
.rel-pane .phd{padding:8px 12px;background:var(--surface2);border-bottom:1px solid var(--line);font-size:12.5px;font-weight:650;display:flex;justify-content:space-between;align-items:center}
.rel-pane .pbody{max-height:390px;overflow-y:auto;padding:6px}
.rel-item{padding:7px 9px;border-radius:7px;cursor:pointer;border:1px solid transparent;margin-bottom:4px;background:var(--surface)}
.rel-item:hover{border-color:var(--accent)}
.rel-item .r1{display:flex;align-items:center;gap:6px;flex-wrap:wrap;font-family:var(--mono);font-size:12px}
.rel-item .r1 b{color:var(--accent)}
.rel-item .r2{font-family:var(--mono);font-size:11px;color:var(--muted);margin-top:2px}
.rel-item .r3{font-size:12px;color:var(--muted);margin-top:2px}

.tree-bar{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-bottom:8px;font-size:12.5px}
.tree-box{border:1px solid var(--line);border-radius:10px;background:var(--bg);padding:10px 12px;max-height:430px;overflow:auto;font-family:var(--mono);font-size:12px}
.tnode{padding:3px 0}
.trow{display:flex;align-items:center;gap:6px;flex-wrap:wrap;padding:3px 6px;border-radius:6px}
.trow:hover{background:var(--surface2)}
.ttgl{width:18px;height:18px;border:1px solid var(--line);background:var(--surface);color:var(--muted);border-radius:4px;font-size:11px;line-height:1;cursor:pointer;display:inline-grid;place-items:center;padding:0;flex-shrink:0}
.tchild{margin-left:18px;padding-left:10px;border-left:1px dashed var(--line)}

.filter-bar{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:10px 0}
#toast{position:fixed;left:50%;bottom:24px;transform:translate(-50%,16px);opacity:0;background:var(--accent);color:#fff;font-family:var(--mono);font-size:12px;padding:7px 14px;border-radius:8px;pointer-events:none;transition:.2s;z-index:120}
#toast.show{opacity:1;transform:translate(-50%,0)}

footer{color:var(--muted);font-size:12.5px;border-top:1px solid var(--line);padding-top:16px;margin-top:30px}
@media(max-width:1120px){.shell{grid-template-columns:1fr}.toc{position:static;height:auto;border-right:none;border-bottom:1px solid var(--line);padding:18px 20px}.toc a{display:inline-block;margin:2px 4px 2px 0;border-left:none}main{padding:24px 18px 70px}.exp-shell{grid-template-columns:1fr}.exp-list{height:320px}.rel-cols{grid-template-columns:1fr}.grid2,.grid3{grid-template-columns:1fr}}
</style>
</head>
<body>
<div id="progress"></div>
<button class="theme-btn" id="themeBtn" title="切换亮/暗主题">&#9789;</button>
<div id="toast"></div>

<div class="shell">
<aside class="toc">
  <div class="brand"><i></i>UICode · 调用图谱</div>
  <div class="sub">四层架构 / 三产品函数链路对照</div>
  <a href="#overview" class="active">00 · 新手阅读路线</a>
  <a href="#sec-boot">01 · 启动与装配全链路</a>
  <a href="#sec-threads">02 · 真机三线程与主循环</a>
  <a href="#sec-keys">03 · 按键事件全链路</a>
  <a href="#sec-ipc">04 · 双向 IPC 闭环</a>
  <a href="#sec-menu-i18n">05 · 菜单导航与语言切换</a>
  <a href="#sec-playback">06 · 媒体回放与缩略图</a>
  <a href="#sec-matrix">07 · 三产品模块与 IPC 对照</a>
  <a href="#sec-explorer">08 · 全仓函数调用浏览器</a>
  <div class="rel-docs">
    <div class="lbl">配套架构文档</div>
    <a href="architecture.md" target="_blank">architecture.md · 架构总览</a>
    <a href="ipc-layer.html" target="_blank">ipc-layer.html · IPC 解剖</a>
    <a href="ipc-api-cheatsheet.html" target="_blank">ipc-api-cheatsheet.html · 93 请求</a>
  </div>
</aside>

<main>
<header class="hero" id="overview">
  <div class="eyebrow">UICode · Function Call Graph &amp; Source Reading Map</div>
  <h1>从架构到源码：<em>函数调用关系全景图谱</em></h1>
  <p class="lede">
    由 <code>tools/gen_call_graph.py</code> 从仓库真实 C 源码自动提取并校验。
    第 01–06 节按运行时场景串起核心时序链路；第 07 节自动汇总三产品文件与 IPC 订阅对照；第 08 节可像 IDE 一样即时查看全仓任意函数的上下游调用、LVGL 事件回调、IPC 派发与多态钩子。
    <br><strong>交互提示</strong>：页面中任意蓝色函数标签（如 <button class="fn-link" data-fn="ui/app/linux_main.c::main">linux_main.c::main</button>）均可点击，直接跳转到 08 节浏览器查看它的完整上下游！
  </p>
  <div class="chips">
    <span class="chip">C11 + LVGL 9.6</span>
    <span class="chip">4 层严格单向依赖</span>
    <span class="chip">ZK1756 / BS7535 / RG26C</span>
    <a class="chip" href="#sec-explorer">直接打开 08 · 函数浏览器 ↓</a>
  </div>
  <div class="stats"><!--__STATS__--></div>

  <div class="roadmap">
    <div class="road-card">
      <span class="step-n">ROUTE 01</span>
      <b>先看宿主入口与装配</b>
      <p>读 <button class="fn-link" data-fn="ui/app/linux_main.c::main">linux_main::main</button> 或 <button class="fn-link" data-fn="ui/app/sim_main.c::main">sim_main::main</button> 如何通过 <code>ui_product_get_descriptor()</code> 零条件编译启动 3 款产品。</p>
    </div>
    <div class="road-card">
      <span class="step-n">ROUTE 02</span>
      <b>再追按键与焦点状态机</b>
      <p>读 <button class="fn-link" data-fn="ui/base/keypad_indev.c::keypad_read_cb">keypad_read_cb</button> 如何把按键送进 <code>lv_group</code>，各控制器如何靠 <code>*_bind()</code> 挂回调。</p>
    </div>
    <div class="road-card">
      <span class="step-n">ROUTE 03</span>
      <b>打通 IPC 收发闭环</b>
      <p>出站走 <code>ui_ipc_send_*</code> → <button class="fn-link" data-fn="ui/ipc/client/client.c::ui_ipc_request">ui_ipc_request</button>；入站由 <button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::ui_ipc_dispatch_frame">ui_ipc_dispatch_frame</button> 回调产品 <code>*_ipc_bridge.c</code>。</p>
    </div>
    <div class="road-card">
      <span class="step-n">ROUTE 04</span>
      <b>选定产品专注读源码</b>
      <p>在 08 节切换「专注 ZK1756 / BS7535 / RG26C」作用域，屏蔽其余产品干扰，逐层展开调用树。</p>
    </div>
  </div>
</header>

<!-- ======================== 01 ======================== -->
<section id="sec-boot">
  <h2><span class="no">01</span>启动、装配与退出全链路</h2>
  <p class="hint">同一个宿主通过链接期多态调用产品的 <code>ui_product_get_descriptor()</code>，完成初始化与回收。点击下方的宿主或产品标签切换查看。</p>

  <div class="tabs" data-tabgroup="boot">
    <button class="on" data-tab="boot-linux">真机宿主 · linux_main.c</button>
    <button data-tab="boot-sim">模拟器宿主 · sim_main.c</button>
    <button data-tab="boot-zk">产品装配 · ZK1756 / BS7535</button>
    <button data-tab="boot-rg">产品装配 · RG26C</button>
  </div>

  <div class="tabpanel on" data-panel="boot-linux">
    <div class="card">
      <ol class="steps">
        <li>
          <div class="st"><span class="who ui">main</span><button class="fn-link" data-fn="ui/app/linux_main.c::main">linux_main.c::main</button> 读描述符并解析命令行</div>
          <p class="desc">调用多态入口 <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::ui_product_get_descriptor">ui_product_get_descriptor</button>，随后解析 <code>-l/-p/-s/-r/-W/-H/-f/-i/-L/-v</code> 并通过 <code>pthread_sigmask</code> 在主线程屏蔽 <code>SIGINT/SIGTSTP/SIGTERM</code>（子线程继承屏蔽掩码）。</p>
        </li>
        <li>
          <div class="st"><span class="who ui">main</span>初始化 LVGL、FBDEV 显示、图片重定向与按键输入</div>
          <p class="desc"><code>lv_init()</code> → <button class="fn-link" data-fn="ui/app/linux_main.c::init_linux_fbdev">init_linux_fbdev</button>（创建 <code>/dev/fb0</code> ARGB8888 单缓冲局部渲染）→ <button class="fn-link" data-fn="ui/base/image_path.c::ui_image_path_init">ui_image_path_init</button>（钩住 stdio 驱动 <code>open_cb</code>）→ <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_set_config">ui_keypad_set_config</button> → <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_init">ui_keypad_init</button>。</p>
        </li>
        <li>
          <div class="st"><span class="who hk">hook</span>触发产品装配 <code>desc-&gt;init(&amp;args)</code></div>
          <p class="desc">链接哪个产品就进入 <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::zk_product_init">zk_product_init</button> / <button class="fn-link" data-fn="ui/products/bs7535/product_descriptor.c::bs_product_init">bs_product_init</button> / <button class="fn-link" data-fn="ui/products/rg26c/product_descriptor.c::rg_product_init">rg_product_init</button>。</p>
        </li>
        <li>
          <div class="st"><span class="who ui">runtime</span>阻塞进入三线程主运行时 <button class="fn-link" data-fn="ui/app/runtime_linux.c::ui_runtime_run_linux">ui_runtime_run_linux</button></div>
          <p class="desc">打开 SysV 收发队列、注册发送端并建 3 条线程（详见 02 节）；当收到 <code>SIGINT/SIGTERM</code> 或收包错误退出后，依次调用 <code>desc-&gt;deinit()</code> → <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_deinit">ui_keypad_deinit</button> → <code>lv_deinit()</code>。</p>
        </li>
      </ol>
    </div>
  </div>

  <div class="tabpanel" data-panel="boot-sim">
    <div class="card">
      <ol class="steps">
        <li>
          <div class="st"><span class="who ui">sim</span><button class="fn-link" data-fn="ui/app/sim_main.c::main">sim_main.c::main</button> 初始化 LVGL 与 SDL2 窗口</div>
          <p class="desc">先 <code>lv_init()</code> → <button class="fn-link" data-fn="ui/app/sim_main.c::parse_sim_args">parse_sim_args</button>（含 <code>-fb</code>、<code>--mock</code>、<code>--ipc-selftest</code>、<code>--ipc-menu</code>、<code>--keys</code>）→ <code>lv_sdl_window_create</code> + <code>lv_sdl_mouse_create</code>。</p>
        </li>
        <li>
          <div class="st"><span class="who ui">sim</span>挂模拟传输后端并装配产品</div>
          <p class="desc"><button class="fn-link" data-fn="ui/base/image_path.c::ui_image_path_init">ui_image_path_init</button> → <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_init">ui_ipc_event_queue_init</button> → <button class="fn-link" data-fn="ui/ipc/transport/sim_transport.c::ui_ipc_sim_transport_init">ui_ipc_sim_transport_init</button>（注册 <button class="fn-link" data-fn="ui/ipc/transport/sim_transport.c::sim_tx_handler">sim_tx_handler</button>）→ <code>ui_keypad_init()</code> → <code>desc-&gt;init(&amp;args)</code> → 若非空立即调 <code>desc-&gt;on_ipc_ready()</code>。</p>
        </li>
        <li>
          <div class="st"><span class="who hk">hook</span>创建虚拟按键浮层与执行模拟器钩子</div>
          <p class="desc"><button class="fn-link" data-fn="ui/app/sim_main.c::create_sim_key_overlay">create_sim_key_overlay</button> 在 <code>lv_layer_sys()</code> 创建 <code>UP/ENTER/DOWN(/ESC)</code> 浮层按钮，随后触发 <code>sim_hooks-&gt;on_sim_start</code> 与 <code>--mock</code> 时的 <code>on_sim_mock</code>。</p>
        </li>
        <li>
          <div class="st"><span class="who ui">sim</span>单线程主循环：IPC 派发 + 键脚本 + LVGL 刷新</div>
          <p class="desc">每帧 <code>[1,16]ms</code> 循环：<button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::ui_ipc_process_pending_events">ui_ipc_process_pending_events</button> → 若有 <code>--keys</code> 注入 <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_simulate_slot">ui_keypad_simulate_slot</button> 并在末键 18 帧后触发 <code>on_sim_keys_done</code> → <code>lv_timer_handler()</code>。</p>
        </li>
      </ol>
    </div>
  </div>

  <div class="tabpanel" data-panel="boot-zk">
    <div class="card">
      <p class="hint">ZK1756 与 BS7535 装配顺序完全镜像（以 ZK1756 为例，BS7535 同名替换为 <code>bs_*</code>）：</p>
      <div class="chain-box">
        <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::zk_product_init">zk_product_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/state/zk_state.c::zk_state_init">zk_state_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/resources/font_table.c::zk_fonts_init">zk_fonts_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_init">ui_i18n_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/ipc/zk_ipc_bridge.c::zk_ipc_bridge_init">zk_ipc_bridge_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/views/zk_views.c::zk_views_init">zk_views_init</button>
      </div>
      <div class="chain-box">
        <span class="who ui">控制器绑定</span>
        <button class="fn-link" data-fn="ui/products/zk1756/features/menu_nav.c::zk_menu_nav_bind_top">zk_menu_nav_bind_top</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/video_ctrl.c::zk_video_ctrl_bind">zk_video_ctrl_bind</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/settings_ctrl.c::zk_settings_ctrl_bind">zk_settings_ctrl_bind</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/compass_badpixel_ctrl.c::zk_compass_badpixel_ctrl_bind">zk_compass_badpixel_ctrl_bind</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::zk_reticle_ctrl_bind">zk_reticle_ctrl_bind</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/playback_ctrl.c::zk_playback_ctrl_bind">zk_playback_ctrl_bind</button>
      </div>
      <p class="desc">最后 <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_add_listener">ui_i18n_add_listener</button> 注册 <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::on_relocalize_observer">on_relocalize_observer</button> 并立即首刷，再启动 1 秒时钟 <button class="fn-link" data-fn="ui/kit/clock_timer.c::ui_clock_timer_start">ui_clock_timer_start</button>；通道就绪后 <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::zk_product_on_ipc_ready">zk_product_on_ipc_ready</button> 主动发查询通用/媒体配置。</p>
    </div>
  </div>

  <div class="tabpanel" data-panel="boot-rg">
    <div class="card">
      <p class="hint">RG26C 装配更精简：菜单与自检全部收敛到 <code>menu_ctrl.c</code>，<code>on_ipc_ready = NULL</code>（启动被动等待 <code>DeviceInitConfig</code> / <code>DeviceAbility</code> 通知）：</p>
      <div class="chain-box">
        <button class="fn-link" data-fn="ui/products/rg26c/product_descriptor.c::rg_product_init">rg_product_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/state/rg_state.c::rg_state_init">rg_state_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/resources/font_table.c::rg_fonts_init">rg_fonts_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_init">ui_i18n_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/ipc/rg_ipc_bridge.c::rg_ipc_bridge_init">rg_ipc_bridge_init</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/views/rg_views.c::rg_views_init">rg_views_init</button>
      </div>
      <div class="chain-box">
        <span class="who ui">控制器绑定</span>
        <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::rg_menu_ctrl_bind">rg_menu_ctrl_bind</button>
        <button class="fn-link" data-fn="ui/products/rg26c/features/playback_ctrl.c::rg_playback_ctrl_bind">rg_playback_ctrl_bind</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_add_listener">ui_i18n_add_listener</button>(<button class="fn-link" data-fn="ui/products/rg26c/product_descriptor.c::on_relocalize_observer">on_relocalize_observer</button>)
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/kit/clock_timer.c::ui_clock_timer_start">ui_clock_timer_start</button>(<button class="fn-link" data-fn="ui/products/rg26c/product_descriptor.c::on_clock_tick">on_clock_tick</button>)
      </div>
    </div>
  </div>
</section>

<!-- ======================== 02 ======================== -->
<section id="sec-threads">
  <h2><span class="no">02</span>真机三线程与主循环脉络</h2>
  <p class="hint">真机下所有 LVGL 对象操作、状态机与出站组帧都在 <code>ui_thread_main</code> 单线程执行；<code>rx</code> 线程只负责 <code>msgrcv</code> 收帧入队，零 LVGL 触摸。</p>

  <div class="grid3">
    <div class="card">
      <div class="st"><span class="who fw">signal_thread</span><button class="fn-link" data-fn="ui/app/runtime_linux.c::signal_thread_main">signal_thread_main</button></div>
      <p class="hint">由 <button class="fn-link" data-fn="ui/app/runtime_linux.c::ui_runtime_run_linux">ui_runtime_run_linux</button> 拉起。<code>sigwait</code> 阻塞等待信号：收到 <code>SIGINT/SIGTERM</code> 置 <code>runtime-&gt;quit = 1</code> 并调 <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_stop">ui_ipc_event_queue_stop</button> 唤醒 UI 线程；收到 <code>SIGTSTP</code> 转发 <code>SIGSTOP</code>。</p>
    </div>
    <div class="card">
      <div class="st"><span class="who rx">rx_thread</span><button class="fn-link" data-fn="ui/ipc/transport/sysv_transport.c::ui_ipc_sysv_receiver_thread">ui_ipc_sysv_receiver_thread</button></div>
      <p class="hint">循环 <code>msgrcv(..., -MSG_4_REQ_RES_BUTT, MSG_NOERROR | IPC_NOWAIT)</code>（负 <code>msgtyp</code> 会优先出队较小 <code>mtype</code>），空时 <code>usleep(10ms)</code>；做 4..640B 粗过滤后调 <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_push">ui_ipc_event_queue_push</button>。</p>
    </div>
    <div class="card">
      <div class="st"><span class="who ui">ui_thread</span><button class="fn-link" data-fn="ui/app/runtime_linux.c::ui_thread_main">ui_thread_main</button></div>
      <p class="hint">入口先调 <code>desc-&gt;on_ipc_ready()</code>，随后每轮：<button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::ui_ipc_process_pending_events">ui_ipc_process_pending_events</button>（每 tick 至多 8 帧）→ <code>lv_timer_handler()</code> → <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_wait">ui_ipc_event_queue_wait</button> 睡眠等待新消息或下一帧超时（钳位 <code>[1,1000]ms</code>）。</p>
    </div>
  </div>

  <div class="note ok">
    <b>无死锁 4 步退出时序（runtime_linux.c L120-136）</b>
    ① <code>pthread_join(ui_tid)</code> 等待 UI 线程退出（保证不再发业务包）→ ② 置 <code>quit=1</code> 并 <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_stop">ui_ipc_event_queue_stop</button> 唤醒可能卡在满队列 <code>push</code> 的 rx 线程 → ③ <button class="fn-link" data-fn="ui/ipc/transport/sysv_transport.c::ui_ipc_sysv_unregister">ui_ipc_sysv_unregister</button> 发 <code>Register(0)</code> → ④ <code>pthread_join(rx_tid)</code> 并取消回收 <code>sig_tid</code>。
  </div>
</section>

<!-- ======================== 03 ======================== -->
<section id="sec-keys">
  <h2><span class="no">03</span>按键事件全链路（真机 IPC &amp; 模拟器虚拟键）</h2>
  <p class="hint">不管来自真机主控的 IPC 键码，还是 Windows 模拟器的鼠标点击，最终都会在 <button class="fn-link" data-fn="ui/base/keypad_indev.c::keypad_read_cb">keypad_read_cb</button> 汇合，变成 LVGL 焦点组对象上的 <code>LV_EVENT_KEY</code>。</p>

  <div class="chain-box">
    <span class="who rx">真机按键</span>
    <button class="fn-link" data-fn="ui/products/zk1756/ipc/zk_ipc_bridge.c::on_key_event">on_key_event</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_inject_ipc_code">ui_keypad_inject_ipc_code</button>
    <span class="chain-arr">↘</span>
    <button class="fn-link" data-fn="ui/base/keypad_indev.c::ui_keypad_simulate_slot">ui_keypad_simulate_slot</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/base/keypad_indev.c::keypad_read_cb">keypad_read_cb</button>
    <span class="chain-arr">→</span>
    <code>LV_EVENT_KEY</code>
  </div>
  <div class="chain-box">
    <span class="who ui">模拟器按钮</span>
    <button class="fn-link" data-fn="ui/app/sim_main.c::sim_button_click_cb">sim_button_click_cb</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/products/rg26c/sim/rg_sim.c::on_sim_key_click">on_sim_key_click</button>
    <span class="hint">（无主控首按唤出主菜单并消费）</span>
    <span class="chain-arr">↗</span>
  </div>

  <div class="tabs" data-tabgroup="keys">
    <button class="on" data-tab="keys-zk">ZK1756 / BS7535（4 键槽，预处理优先）</button>
    <button data-tab="keys-rg">RG26C（3 键槽，inMenu 二选一）</button>
  </div>

  <div class="tabpanel on" data-panel="keys-zk">
    <div class="card">
      <p class="hint">4 逻辑键槽：<code>0=UP</code>、<code>1=ENTER</code>、<code>2=DOWN</code>、<code>3=ESC</code>（全产品 <code>LV_KEY_UP</code>=下一项/+1，<code>LV_KEY_DOWN</code>=上一项/-1；槽 3 ESC 无物理 IPC keyCode，靠 <button class="fn-link" data-fn="ui/products/zk1756/ipc/zk_ipc_bridge.c::on_main_menu_operate">on_main_menu_operate</button>(action=0,option=0) 注入）。</p>
      <div class="chain-box">
        <span class="who ui">L1 翻页</span>
        <button class="fn-link" data-fn="ui/products/zk1756/features/menu_nav.c::top_nav_preprocess_cb">top_nav_preprocess_cb</button>
        <span class="hint">(LV_EVENT_PREPROCESS 跨 3 页环形切页 + stop_processing)</span>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/features/menu_nav.c::zk_menu_focus_top_page">zk_menu_focus_top_page</button>
      </div>
      <div class="chain-box">
        <span class="who ui">L1 行分流</span>
        <button class="fn-link" data-fn="ui/products/zk1756/features/video_ctrl.c::top_adjust_event_cb">top_adjust_event_cb</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/video_ctrl.c::top_lrf_event_cb">top_lrf_event_cb</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/settings_ctrl.c::top_settings_event_cb">top_settings_event_cb</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::top_reticle_ballistic_cb">top_reticle_ballistic_cb</button>
        <button class="fn-link" data-fn="ui/products/zk1756/features/playback_ctrl.c::top_playback_event_cb">top_playback_event_cb</button>
      </div>
    </div>
  </div>

  <div class="tabpanel" data-panel="keys-rg">
    <div class="card">
      <p class="hint">3 逻辑键槽：<code>0=ENTER</code>、<code>1=UP</code>、<code>2=DOWN</code>（无 ESC，每层末尾自带「返回」项）。<button class="fn-link" data-fn="ui/products/rg26c/ipc/rg_ipc_bridge.c::on_key_event">on_key_event</button> 按 <code>inMenu</code> 严格二选一：<code>inMenu==1</code> 走 <code>ui_keypad_inject_ipc_code</code>，否则刷新 <button class="fn-link" data-fn="ui/products/rg26c/views/frame_bar_view.c::rg_frame_bar_set_key_status">rg_frame_bar_set_key_status</button>。</p>
      <div class="chain-box">
        <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::top_icon_event_cb">top_icon_event_cb</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::open_submenu">open_submenu</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::submenu_row_event_cb">submenu_row_event_cb</button>
        <span class="hint">(NAV 移焦 ↔ SELECT 单行锁组调值)</span>
      </div>
    </div>
  </div>
</section>

<!-- ======================== 04 ======================== -->
<section id="sec-ipc">
  <h2><span class="no">04</span>双向 IPC 闭环链路（出站 / 入站 + 3 个端到端实例）</h2>
  <p class="hint"><code>ui/ipc/</code> 完全不依赖 LVGL。下面两行展示了全部 93 条出站请求与 133 条入站通知/响应的必经管道，以及 3 个典型业务闭环。</p>

  <div class="chain-box">
    <span class="who ui">出站</span>
    <code>ui_ipc_send_xxx()</code>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/client/client.c::ui_ipc_request">ui_ipc_request</button>
    <span class="chain-arr">→</span>
    <code>validator()</code>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/client/client.c::ui_ipc_send_raw">ui_ipc_send_raw</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/codec/decoder.c::ui_ipc_encode_frame">ui_ipc_encode_frame</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/transport/sim_transport.c::ui_ipc_transport_send">ui_ipc_transport_send</button>
  </div>
  <div class="chain-box">
    <span class="who rx">入站</span>
    <button class="fn-link" data-fn="ui/ipc/transport/event_queue.c::ui_ipc_event_queue_push">event_queue_push</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::ui_ipc_process_pending_events">process_pending_events</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::ui_ipc_dispatch_frame">ui_ipc_dispatch_frame</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/codec/validator.c::ui_ipc_validate_message">ui_ipc_validate_message</button>
    <span class="chain-arr">→</span>
    <button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::dispatch_notification">dispatch_notification</button> / <button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::dispatch_response">dispatch_response</button>
  </div>

  <div class="tabs" data-tabgroup="ipc-ex">
    <button class="on" data-tab="ex-param">案例 1：菜单调参（伪彩 / 亮度）</button>
    <button data-tab="ex-reticle">案例 2：ZK1756 分划板增删距离（4 级状态机）</button>
    <button data-tab="ex-sysinfo">案例 3：系统信息双请求聚合</button>
  </div>

  <div class="tabpanel on" data-panel="ex-param">
    <div class="card">
      <p><strong>ZK1756 亮度调节（即时写 state + 刷新文本并发请求，无独立响应订阅）</strong>：<button class="fn-link" data-fn="ui/products/zk1756/features/video_ctrl.c::top_adjust_event_cb">top_adjust_event_cb</button> → 直接 <code>lv_label_set_text_fmt</code> 刷行值并调 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_infrared_brightness">ui_ipc_send_infrared_brightness</button>。</p>
      <p style="margin:0"><strong>RG26C 伪彩切换（响应到达才更新，非乐观）</strong>：<button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::submenu_row_event_cb">submenu_row_event_cb</button> 记 <code>pseudo_pre_idx</code> 并发 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_infrared_pseudo_color">ui_ipc_send_infrared_pseudo_color</button> → 异步响应经 <button class="fn-link" data-fn="ui/products/rg26c/ipc/rg_ipc_bridge.c::on_rsp_infrared_pseudo_color">on_rsp_infrared_pseudo_color</button> → <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::rg_menu_on_pseudocolor_rsp">rg_menu_on_pseudocolor_rsp</button>（成功提交并更新 OSD 极性图，失败回滚）。</p>
    </div>
  </div>

  <div class="tabpanel" data-panel="ex-reticle">
    <div class="card">
      <ol class="steps">
        <li><div class="st">L1 → L2 分划板子菜单</div><p class="desc"><button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::top_reticle_ballistic_cb">top_reticle_ballistic_cb</button> 打开 L2；切枪时 <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::l2_fixed_row_cb">l2_fixed_row_cb</button> 发 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_weapon_mark_config_operate">ui_ipc_send_weapon_mark_config_operate</button>（UI 0-based +1 转协议 1-based）。</p></li>
        <li><div class="st">新增/修改距离（4 位数字编辑器）</div><p class="desc"><button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::open_distance_editor">open_distance_editor</button> → <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::dist_editor_digit_cb">dist_editor_digit_cb</button> / <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::dist_editor_btn_cb">dist_editor_btn_cb</button> 发 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_weapon_operate_shoot_distance">ui_ipc_send_weapon_operate_shoot_distance</button> → 响应经 <button class="fn-link" data-fn="ui/products/zk1756/ipc/zk_ipc_bridge.c::on_rsp_weapon_operate_shoot_distance">on_rsp_weapon_operate_shoot_distance</button> → <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::zk_reticle_on_rsp_operate_distance">zk_reticle_on_rsp_operate_distance</button>。</p></li>
        <li><div class="st">L2 → L3 → L4 校零调坐标</div><p class="desc"><button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::l2_dist_row_cb">l2_dist_row_cb</button> 先查单档偏移再进 L3；<button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::l3_distance_row_cb">l3_distance_row_cb</button> 进 L4 后由 <button class="fn-link" data-fn="ui/products/zk1756/features/reticle_ctrl.c::l4_calibration_row_cb">l4_calibration_row_cb</button> 发 <code>moveDir</code>（-1/0/1/2/3/4）。</p></li>
      </ol>
    </div>
  </div>

  <div class="tabpanel" data-panel="ex-sysinfo">
    <div class="card">
      <p style="margin:0">用户在设置页按 System Info（<button class="fn-link" data-fn="ui/products/zk1756/features/settings_ctrl.c::settings_sub_event_cb">settings_sub_event_cb</button> / <button class="fn-link" data-fn="ui/products/rg26c/features/menu_ctrl.c::submenu_row_event_cb">rg submenu_row_event_cb</button>）连续发出 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_get_app_version">ui_ipc_send_get_app_version</button> 与 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_get_wifi_info">ui_ipc_send_get_wifi_info</button>；入站经 <button class="fn-link" data-fn="ui/ipc/codec/decoder.c::ui_ipc_decode_version_info">ui_ipc_decode_version_info</button> 和 <button class="fn-link" data-fn="ui/ipc/codec/decoder.c::ui_ipc_decode_wifi_info">ui_ipc_decode_wifi_info</button> 解码成 DTO，在 ZK 侧分别调用 <button class="fn-link" data-fn="ui/products/zk1756/features/settings_ctrl.c::zk_settings_show_app_version">zk_settings_show_app_version</button> 与 <button class="fn-link" data-fn="ui/products/zk1756/features/settings_ctrl.c::zk_settings_show_wifi_info">zk_settings_show_wifi_info</button> 弹出信息框。</p>
    </div>
  </div>
</section>

<!-- ======================== 05 ======================== -->
<section id="sec-menu-i18n">
  <h2><span class="no">05</span>菜单级联重排、弹窗栈与多语言热切换</h2>
  <div class="grid2">
    <div class="card">
      <h3>ZK1756 / BS7535 多层菜单与弹窗栈</h3>
      <p class="hint"><strong>L1/L2/L3/L4 层叠重排</strong>：每次开合子菜单或弹框，调用 <button class="fn-link" data-fn="ui/products/zk1756/features/menu_nav.h::zk_menu_relayout">zk_menu_relayout</button> → <button class="fn-link" data-fn="ui/products/zk1756/views/menu_view.c::zk_menu_layout_apply">zk_menu_layout_apply</button> 动态计算最右可见层的 X 坐标，确保层间紧贴不遮挡姿态刻度。</p>
      <p class="hint" style="margin:0"><strong>跨屏模态（<code>popup_stack</code>）</strong>：仅关机确认框和开机自检屏入栈 <button class="fn-link" data-fn="ui/kit/popup_stack.c::ui_popup_stack_push">ui_popup_stack_push</button>（冻结并保存下层组，关闭时 <button class="fn-link" data-fn="ui/kit/popup_stack.c::ui_popup_stack_pop">ui_popup_stack_pop</button> 原子还原现场）；其余主屏弹框由控制器调 <button class="fn-link" data-fn="ui/kit/focus_mgr.c::ui_focus_set_list">ui_focus_set_list</button> 管理。</p>
    </div>
    <div class="card">
      <h3>多语言热切换观察者链</h3>
      <p class="hint">无论在设置菜单切语言还是收到主控语言配置，统一走下方观察者广播链自动重译全部已建 LVGL Label（无需销毁重建视图）：</p>
      <div class="chain-box">
        <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_select_by_lang_id">ui_i18n_select_by_lang_id</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/kit/i18n.c::ui_i18n_notify_listeners">ui_i18n_notify_listeners</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/product_descriptor.c::on_relocalize_observer">on_relocalize_observer</button>
        <span class="chain-arr">→</span>
        <button class="fn-link" data-fn="ui/products/zk1756/views/zk_views.c::zk_views_relocalize">zk_views_relocalize</button>
        <span class="hint">/</span>
        <button class="fn-link" data-fn="ui/products/rg26c/views/rg_views.c::rg_views_relocalize">rg_views_relocalize</button>
      </div>
    </div>
  </div>
</section>

<!-- ======================== 06 ======================== -->
<section id="sec-playback">
  <h2><span class="no">06</span>媒体回放分页与缩略图 TJPGD 解码链路</h2>
  <p class="hint">三款产品共用 <button class="fn-link" data-fn="ui/kit/media_browser/media_paging.c::ui_media_apply_page_response">ui_media_apply_page_response</button> 分页状态机与 <button class="fn-link" data-fn="ui/kit/media_browser/thumb_loader.c::ui_thumb_load_to_image">ui_thumb_load_to_image</button> 同步 TJPGD RGB888 解码器。</p>
  <div class="card">
    <ol class="steps">
      <li>
        <div class="st"><span class="who ui">进回放</span>查列表并切屏</div>
        <p class="desc">ZK1756：<button class="fn-link" data-fn="ui/products/zk1756/features/playback_ctrl.c::zk_playback_enter">zk_playback_enter</button>（隐藏分划叠加层、置 <code>in_playback_page</code>）；RG26C：<button class="fn-link" data-fn="ui/products/rg26c/features/playback_ctrl.c::rg_playback_enter_from_menu">rg_playback_enter_from_menu</button>。共同构造 <button class="fn-link" data-fn="ui/kit/media_browser/media_paging.c::ui_media_build_list_request">ui_media_build_list_request</button> 发 <button class="fn-link" data-fn="ui/ipc/client/request_list.h::ui_ipc_send_get_media_file_list">ui_ipc_send_get_media_file_list</button>。</p>
      </li>
      <li>
        <div class="st"><span class="who rx">收列表</span>变长解码 + 单次目录建索引</div>
        <p class="desc"><button class="fn-link" data-fn="ui/ipc/dispatch/dispatcher.c::dispatch_response">dispatch_response</button> 调 <button class="fn-link" data-fn="ui/ipc/codec/decoder.c::ui_ipc_decode_media_list">ui_ipc_decode_media_list</button> → <button class="fn-link" data-fn="ui/products/zk1756/features/playback_ctrl.c::zk_playback_on_rsp_file_list">zk_playback_on_rsp_file_list</button>（或 <button class="fn-link" data-fn="ui/products/rg26c/features/playback_ctrl.c::rg_playback_on_rsp_file_list">rg_playback_on_rsp_file_list</button>）。ZK/BS 每页单次构建 <button class="fn-link" data-fn="ui/kit/media_browser/thumb_loader.c::ui_thumb_dir_index_build">ui_thumb_dir_index_build</button> 再循环 <button class="fn-link" data-fn="ui/kit/media_browser/thumb_loader.c::ui_thumb_resolve_path">ui_thumb_resolve_path</button> 匹配缩略图。</p>
      </li>
      <li>
        <div class="st"><span class="who ui">刷卡片</span>同步解码与严格释放 RGB888 缓冲</div>
        <p class="desc"><button class="fn-link" data-fn="ui/products/zk1756/views/playback_view.c::zk_playback_view_set_items">zk_playback_view_set_items</button> / <button class="fn-link" data-fn="ui/products/rg26c/views/playback_view.c::rg_playback_view_set_items">rg_playback_view_set_items</button> 对每张可见缩略图调 <button class="fn-link" data-fn="ui/kit/media_browser/thumb_loader.c::ui_thumb_load_to_image">ui_thumb_load_to_image</button>；切页/离开/销毁前调 <button class="fn-link" data-fn="ui/kit/media_browser/thumb_loader.c::ui_thumb_release">ui_thumb_release</button> 先解绑 <code>lv_image_set_src(img, NULL)</code> 再释放堆内存，防止 UAF。</p>
      </li>
      <li>
        <div class="st"><span class="who ui">删除 / 翻页</span>防空页回退一页</div>
        <p class="desc">删除成功后 <button class="fn-link" data-fn="ui/kit/media_browser/media_paging.c::ui_media_delete_start_index">ui_media_delete_start_index</button> 判断当前页是否只剩 1 条，回填新页号并以 <code>UI_MEDIA_REQ_REFRESH</code> 重拉列表。</p>
      </li>
    </ol>
  </div>
</section>

<!-- ======================== 07 ======================== -->
<section id="sec-matrix">
  <h2><span class="no">07</span>三产品模块职责与 IPC 订阅对照矩阵</h2>
  <p class="hint">ZK1756（1024×768）与 BS7535（1280×1024，1.25×）完全镜像，共用相同的调用拓扑；RG26C（1024×768 / 960×720@1280×720 边条）为独立产品流。</p>

  <h3>子表 A · 同职责文件映射（对照目录读源码）</h3>
  <table>
    <thead>
      <tr><th>职责域</th><th>ZK1756</th><th>BS7535（1.25× 镜像）</th><th>RG26C</th></tr>
    </thead>
    <tbody>
      <tr><td>产品描述符与键映射</td><td><code>products/zk1756/product_descriptor.c</code></td><td><code>products/bs7535/product_descriptor.c</code></td><td><code>products/rg26c/product_descriptor.c</code></td></tr>
      <tr><td>全局纯数据状态</td><td><code>state/zk_state.{h,c}</code></td><td><code>state/bs_state.{h,c}</code></td><td><code>state/rg_state.{h,c}</code></td></tr>
      <tr><td>IPC 收发桥接表</td><td><code>ipc/zk_ipc_bridge.{h,c}</code></td><td><code>ipc/bs_ipc_bridge.{h,c}</code></td><td><code>ipc/rg_ipc_bridge.{h,c}</code></td></tr>
      <tr><td>菜单与设备设置控制</td><td><code>features/menu_nav.c</code> + <code>video_ctrl.c</code> + <code>settings_ctrl.c</code> + <code>compass_badpixel_ctrl.c</code></td><td>同左（<code>zk_</code>→<code>bs_</code>）</td><td><code>features/menu_ctrl.c</code>（单一控制器统筹 L1/L2/L3/自检）</td></tr>
      <tr><td>分划板 / 校零状态机</td><td><code>features/reticle_ctrl.{h,c}</code></td><td><code>features/reticle_ctrl.{h,c}</code></td><td>无（RG26C 不含武器分划板）</td></tr>
      <tr><td>媒体回放控制器</td><td><code>features/playback_ctrl.{h,c}</code></td><td><code>features/playback_ctrl.{h,c}</code></td><td><code>features/playback_ctrl.{h,c}</code></td></tr>
      <tr><td>主屏视图与总装配</td><td><code>views/zk_views.c</code> + <code>status_bar_view.c</code> + <code>attitude_view.c</code> + <code>dialogs_view.c</code></td><td><code>views/bs_views.c</code> + 缩放版 <code>status_bar/components/playback/layout_metrics</code></td><td><code>views/rg_views.c</code> + <code>osd_view.c</code> + <code>frame_bar_view.c</code></td></tr>
      <tr><td>菜单 / 回放 / 自检视图</td><td><code>views/menu_view.c</code> + <code>playback_view.c</code> + <code>self_test_view.c</code></td><td>同左（<code>playback_view.c</code> 等含 1.25× 缩放）</td><td><code>views/menu_view.c</code> + <code>playback_view.c</code> + <code>self_test_view.c</code></td></tr>
      <tr><td>字体 / 语言 / 模拟器桩</td><td><code>resources/{font_table,i18n_catalog}.c</code> + <code>sim/zk_sim.c</code></td><td><code>resources/{font_table,i18n_catalog}.c</code> + <code>sim/bs_sim.c</code></td><td><code>resources/{font_table,i18n_catalog}.c</code> + <code>sim/rg_sim.c</code></td></tr>
    </tbody>
  </table>

  <h3>子表 B · 三产品 IPC 订阅对照表（从 <code>dispatcher.c</code> 与各产品 <code>*_ipc_bridge.c</code> 自动提取）</h3>
  <div class="filter-bar">
    <input class="exp-input" id="ipcFilter" type="search" placeholder="过滤 MSG_4_* 消息号、slot 或回调名（例如 COMPASS / RETICLE / MEDIA）...">
    <div class="seg-btns" id="ipcKindBtns">
      <button class="on" data-ik="all">全部</button>
      <button data-ik="notify">通知 (0x02)</button>
      <button data-ik="response">响应 (0x03)</button>
    </div>
    <span class="hint" id="ipcCount"></span>
  </div>
  <table>
    <thead>
      <tr><th>通道</th><th>9341 消息枚举 (<code>MSG_4_*</code>)</th><th>ZK1756 回调</th><th>BS7535 回调</th><th>RG26C 回调</th></tr>
    </thead>
    <tbody id="ipcMatrixBody"></tbody>
  </table>
</section>

<!-- ======================== 08 ======================== -->
<section id="sec-explorer">
  <h2><span class="no">08</span>全仓函数调用关系浏览器</h2>
  <p class="hint">按文件或关键词定位任意函数，实时查看「谁调用/注册了它 (Callers)」与「它调用/注册了谁 (Callees)」，支持向下调用树与向上溯源树。</p>

  <div class="exp-controls">
    <div class="exp-row">
      <span class="scope-lbl">当前阅读产品（自动屏蔽无关产品边）：</span>
      <div class="seg-btns" id="scopeBtns">
        <button class="on" data-scope="all">全部工程</button>
        <button data-scope="zk1756">专注 ZK1756 (+共享层)</button>
        <button data-scope="bs7535">专注 BS7535 (+共享层)</button>
        <button data-scope="rg26c">专注 RG26C (+共享层)</button>
      </div>
      <span style="margin-left:auto;display:flex;gap:6px;flex-wrap:wrap;align-items:center">
        <span class="eb call">call 直接调用</span>
        <span class="eb event">event LVGL回调</span>
        <span class="eb ipc">ipc 协议派发</span>
        <span class="eb hook">hook 钩子/线程</span>
      </span>
    </div>
    <div class="exp-row">
      <div class="seg-btns" id="layerBtns">
        <button class="on" data-layer="all">全部层</button>
        <button data-layer="app">L3 App</button>
        <button data-layer="base">L1 Base</button>
        <button data-layer="ipc">L2 IPC</button>
        <button data-layer="kit">L3 Kit</button>
        <button data-layer="zk1756">ZK1756</button>
        <button data-layer="bs7535">BS7535</button>
        <button data-layer="rg26c">RG26C</button>
      </div>
    </div>
    <div class="exp-row">
      <input class="exp-input" id="fnSearch" type="search" placeholder="搜索函数名、文件、注释或 MSG_4_*（如 zk_product_init、ui_thumb、reticle、MSG_4_）...">
      <select class="exp-select" id="fileSelect">
        <option value="all">全部 .c/.h 文件</option>
      </select>
    </div>
  </div>

  <div class="exp-shell">
    <div class="exp-list" id="fnList"></div>
    <div class="exp-detail">
      <div class="nav-bar">
        <div class="nav-hist">
          <button class="btn-sm" id="btnBack" disabled>&#8592; 后退</button>
          <button class="btn-sm" id="btnFwd" disabled>前进 &#8594;</button>
          <span class="hint" id="crumbInfo"></span>
        </div>
        <div class="tabs" id="viewTabs" style="margin:0">
          <button class="on" data-vtab="io">上下游关系</button>
          <button data-vtab="down">向下调用树</button>
          <button data-vtab="up">向上溯源树</button>
        </div>
      </div>

      <div id="fnCard" class="fn-card"></div>

      <div id="pane-io" class="rel-cols">
        <div class="rel-pane">
          <div class="phd"><span>&#8592; 谁调用 / 注册了它 (Callers)</span><span class="hint" id="inCnt">0</span></div>
          <div class="pbody" id="inList"></div>
        </div>
        <div class="rel-pane">
          <div class="phd"><span>&#8594; 它调用 / 注册了谁 (Callees)</span><span class="hint" id="outCnt">0</span></div>
          <div class="pbody" id="outList"></div>
        </div>
      </div>

      <div id="pane-down" style="display:none">
        <div class="tree-bar">
          <span>最大展开深度：</span>
          <div class="seg-btns" id="downDepthBtns">
            <button data-d="2">2 层</button>
            <button class="on" data-d="3">3 层</button>
            <button data-d="4">4 层</button>
            <button data-d="5">5 层</button>
          </div>
          <span class="hint">点击任意节点名可跳转并以其为根继续追踪；<code>&#8635;</code> 表示递归/环路截断</span>
        </div>
        <div class="tree-box" id="downTree"></div>
      </div>

      <div id="pane-up" style="display:none">
        <div class="tree-bar">
          <span>最大溯源深度：</span>
          <div class="seg-btns" id="upDepthBtns">
            <button data-d="2">2 层</button>
            <button class="on" data-d="3">3 层</button>
            <button data-d="4">4 层</button>
            <button data-d="5">5 层</button>
          </div>
          <span class="hint">反向追溯谁触发了该函数（一路溯源到 <code>main</code> / IPC 分发 / LVGL 按键事件）</span>
        </div>
        <div class="tree-box" id="upTree"></div>
      </div>
    </div>
  </div>
</section>

<footer>
  由 <code>tools/gen_call_graph.py</code> 自动生成于源码仓 <code>ui/</code>（若改动 C 函数或调用关系，重跑 <code>python tools/gen_call_graph.py</code> 即可同步刷新本页）。
</footer>
</main>
</div>

<script>
const GRAPH = /*__GRAPH_DATA__*/;

(function(){
  const nodes = GRAPH.nodes;
  const edges = GRAPH.edges;
  const ipcMatrix = GRAPH.ipc_matrix;
  const idToIdx = Object.create(null);
  const outAll = Array.from({length: nodes.length}, () => []);
  const inAll = Array.from({length: nodes.length}, () => []);

  nodes.forEach((n, i) => { idToIdx[n.id] = i; });
  edges.forEach((e) => {
    const [s, t, ln, k, lbl] = e;
    outAll[s].push({idx: t, line: ln, kind: k, label: lbl});
    inAll[t].push({idx: s, line: ln, kind: k, label: lbl});
  });

  const SHARED = new Set(['app', 'base', 'ipc', 'kit']);
  const PRODUCTS = new Set(['zk1756', 'bs7535', 'rg26c']);
  const LAYER_LBL = {
    app: 'L3 App', base: 'L1 Base', ipc: 'L2 IPC', kit: 'L3 Kit',
    zk1756: 'ZK1756', bs7535: 'BS7535', rg26c: 'RG26C'
  };
  const KIND_TEXT = { call: 'call', event: 'event', ipc: 'ipc', hook: 'hook' };

  let state = {
    scope: 'all',
    layer: 'all',
    file: 'all',
    query: '',
    selected: idToIdx['ui/app/linux_main.c::main'] ?? 0,
    vtab: 'io',
    downDepth: 3,
    upDepth: 3,
    history: [],
    histPos: -1
  };

  function esc(s){
    return String(s ?? '').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');
  }

  function showToast(msg){
    const t = document.getElementById('toast');
    t.textContent = msg;
    t.classList.add('show');
    clearTimeout(t._tm);
    t._tm = setTimeout(() => t.classList.remove('show'), 1800);
  }

  function nodeInScope(n, sc){
    if(sc === 'all') return true;
    return n.layer === sc || SHARED.has(n.layer);
  }

  function getScopedOut(i){
    if(state.scope === 'all') return outAll[i];
    return outAll[i].filter(r => nodeInScope(nodes[r.idx], state.scope));
  }
  function getScopedIn(i){
    if(state.scope === 'all') return inAll[i];
    return inAll[i].filter(r => nodeInScope(nodes[r.idx], state.scope));
  }

  /* Theme & Progress & TOC */
  const themeBtn = document.getElementById('themeBtn');
  themeBtn.addEventListener('click', () => {
    const html = document.documentElement;
    const next = html.getAttribute('data-theme') === 'dark' ? 'light' : 'dark';
    html.setAttribute('data-theme', next);
    themeBtn.innerHTML = next === 'dark' ? '&#9788;' : '&#9789;';
  });

  const prog = document.getElementById('progress');
  const tocLinks = Array.from(document.querySelectorAll('.toc a[href^="#"]'));
  const secEls = tocLinks.map(a => document.querySelector(a.getAttribute('href'))).filter(Boolean);
  window.addEventListener('scroll', () => {
    const max = document.documentElement.scrollHeight - window.innerHeight;
    prog.style.width = (max > 0 ? Math.min(100, window.scrollY / max * 100) : 0) + '%';
    let cur = secEls[0];
    for(const s of secEls){
      if(s.getBoundingClientRect().top <= 140) cur = s;
    }
    tocLinks.forEach(a => a.classList.toggle('active', cur && a.getAttribute('href') === '#' + cur.id));
  }, {passive: true});

  /* Generic Tabs for sections 01, 03, 04 */
  document.querySelectorAll('.tabs[data-tabgroup]').forEach(bar => {
    const btns = Array.from(bar.querySelectorAll('button[data-tab]'));
    const parent = bar.parentElement;
    btns.forEach(btn => {
      btn.addEventListener('click', () => {
        const id = btn.getAttribute('data-tab');
        btns.forEach(b => b.classList.toggle('on', b === btn));
        parent.querySelectorAll('.tabpanel[data-panel]').forEach(p => {
          p.classList.toggle('on', p.getAttribute('data-panel') === id);
        });
      });
    });
  });

  /* Populate File Select */
  const fileSelect = document.getElementById('fileSelect');
  function rebuildFileSelect(){
    const prev = state.file;
    const files = Array.from(new Set(
      nodes.filter(n => nodeInScope(n, state.scope) && (state.layer === 'all' || n.layer === state.layer))
           .map(n => n.file)
    )).sort();
    fileSelect.innerHTML = '<option value="all">全部文件 (' + files.length + ')</option>' +
      files.map(f => '<option value="' + esc(f) + '">' + esc(f) + '</option>').join('');
    state.file = files.includes(prev) ? prev : 'all';
    fileSelect.value = state.file;
  }

  /* Render Left Function Directory */
  const fnListEl = document.getElementById('fnList');
  function renderFnList(){
    const q = state.query.trim().toLowerCase();
    const matched = [];
    for(let i = 0; i < nodes.length; i++){
      const n = nodes[i];
      if(!nodeInScope(n, state.scope)) continue;
      if(state.layer !== 'all' && n.layer !== state.layer) continue;
      if(state.file !== 'all' && n.file !== state.file) continue;
      if(q){
        const hay = (n.name + ' ' + n.file + ' ' + n.doc + ' ' + (n.msg || '')).toLowerCase();
        if(!hay.includes(q)) continue;
      }
      matched.push(i);
    }

    if(!matched.length){
      fnListEl.innerHTML = '<div class="empty">无匹配函数，请调整搜索词或层级过滤。</div>';
      return;
    }

    const groups = new Map();
    for(const idx of matched){
      const f = nodes[idx].file;
      if(!groups.has(f)) groups.set(f, []);
      groups.get(f).push(idx);
    }

    const autoOpen = Boolean(q) || state.file !== 'all' || groups.size <= 6;
    const selFile = nodes[state.selected]?.file;
    let html = '';
    for(const [file, idxs] of groups){
      const isOpen = autoOpen || file === selFile;
      html += '<div class="fgrp">';
      html += '<div class="fgrp-hd" data-fgrp="' + esc(file) + '"><span>' + esc(file.replace(/^ui\//, '')) + '</span><span class="cnt">' + idxs.length + '</span></div>';
      html += '<div class="fgrp-items" style="display:' + (isOpen ? 'block' : 'none') + '">';
      for(const idx of idxs){
        const n = nodes[idx];
        const inc = getScopedIn(idx).length;
        const outc = getScopedOut(idx).length;
        html += '<div class="fitem' + (idx === state.selected ? ' on' : '') + '" data-idx="' + idx + '" title="' + esc(n.sig) + '">';
        html += '<span class="fnm">' + (n.st ? '<span style="opacity:.6">S </span>' : '') + esc(n.name) + '</span>';
        html += '<span class="deg">:' + n.line + ' · ' + inc + '↓' + outc + '</span>';
        html += '</div>';
      }
      html += '</div></div>';
    }
    fnListEl.innerHTML = html;
  }

  fnListEl.addEventListener('click', (ev) => {
    const hd = ev.target.closest('.fgrp-hd');
    if(hd){
      const items = hd.nextElementSibling;
      items.style.display = items.style.display === 'none' ? 'block' : 'none';
      return;
    }
    const item = ev.target.closest('.fitem');
    if(item){
      selectNode(Number(item.getAttribute('data-idx')), true);
    }
  });

  function renderRelList(rels, emptyTip){
    if(!rels.length) return '<div class="hint" style="padding:18px;text-align:center">' + emptyTip + '</div>';
    return rels.map(r => {
      const n = nodes[r.idx];
      const lbl = r.label ? ' ' + esc(r.label) : '';
      return '<div class="rel-item" data-jump="' + r.idx + '">' +
        '<div class="r1"><span class="eb ' + r.kind + '">' + KIND_TEXT[r.kind] + lbl + '</span>' +
        '<b>' + esc(n.name) + '</b><span class="lb">' + (LAYER_LBL[n.layer] || n.layer) + '</span></div>' +
        '<div class="r2">' + esc(n.file) + ':' + n.line + '（引用行 :' + r.line + '）</div>' +
        (n.doc ? '<div class="r3">' + esc(n.doc) + '</div>' : '') +
        '</div>';
    }).join('');
  }

  function buildTreeHtml(rootIdx, isDown, maxDepth){
    const seen = new Set([rootIdx]);
    function walk(idx, depth, edgeInfo, visitedPath){
      const n = nodes[idx];
      const hasKids = depth < maxDepth;
      const rawChildren = isDown ? getScopedOut(idx) : getScopedIn(idx);
      const canExpand = hasKids && rawChildren.length > 0 && !edgeInfo?.cycle;
      const openInit = depth < 2;
      let s = '<div class="tnode">';
      s += '<div class="trow">';
      if(canExpand){
        s += '<button class="ttgl" data-tgl="1">' + (openInit ? '−' : '+') + '</button>';
      } else {
        s += '<span style="width:18px;display:inline-block"></span>';
      }
      if(edgeInfo){
        const elbl = edgeInfo.label ? ' ' + esc(edgeInfo.label) : '';
        s += '<span class="eb ' + edgeInfo.kind + '">' + KIND_TEXT[edgeInfo.kind] + elbl + '</span>';
      }
      s += '<button class="fn-link" data-jump="' + idx + '">' + esc(n.name) + '</button>';
      s += '<span class="lb">' + (LAYER_LBL[n.layer] || n.layer) + '</span>';
      s += '<span class="hint">' + esc(n.file.replace(/^ui\//, '')) + ':' + n.line + '</span>';
      if(edgeInfo?.cycle){
        s += '<span class="eb ipc">&#8635; 循环已截断</span>';
      }
      s += '</div>';
      if(canExpand){
        s += '<div class="tchild" style="display:' + (openInit ? 'block' : 'none') + '">';
        for(const r of rawChildren){
          const isCycle = visitedPath.has(r.idx);
          const nextPath = new Set(visitedPath);
          nextPath.add(r.idx);
          s += walk(r.idx, depth + 1, {kind: r.kind, label: r.label, cycle: isCycle}, isCycle ? visitedPath : nextPath);
        }
        s += '</div>';
      }
      s += '</div>';
      return s;
    }
    return walk(rootIdx, 0, null, seen);
  }

  function renderDetail(){
    const idx = state.selected;
    const n = nodes[idx];
    if(!n) return;

    document.getElementById('btnBack').disabled = state.histPos <= 0;
    document.getElementById('btnFwd').disabled = state.histPos >= state.history.length - 1;
    document.getElementById('crumbInfo').textContent = n.file + ':' + n.line + '–' + n.end;

    const card = document.getElementById('fnCard');
    card.innerHTML =
      '<div class="top">' +
        '<div>' +
          '<h3>' + esc(n.name) + '</h3>' +
          '<div class="meta">' +
            '<span class="lb">' + (LAYER_LBL[n.layer] || n.layer) + ' · ' + esc(n.sub) + '</span>' +
            '<span class="lb">' + (n.st ? 'static 内部函数' : 'extern 导出') + '</span>' +
            (n.msg ? '<span class="eb ipc">' + esc(n.msg) + '</span>' : '') +
            '<span>' + esc(n.file) + ':' + n.line + '–' + n.end + '</span>' +
          '</div>' +
        '</div>' +
        '<button class="btn-sm" id="copyLocBtn">复制位置 ' + esc(n.file.split('/').pop()) + ':' + n.line + '</button>' +
      '</div>' +
      '<pre class="sig">' + esc(n.sig) + '</pre>' +
      '<p class="doc">' + (n.doc ? esc(n.doc) : '<span class="hint">（该函数上方未提取到紧邻注释，可对照源码行号直接阅读）</span>') + '</p>';

    document.getElementById('copyLocBtn').addEventListener('click', () => {
      const loc = n.file + ':' + n.line;
      if(navigator.clipboard) navigator.clipboard.writeText(loc).catch(() => {});
      showToast('已复制 ' + loc);
    });

    const ins = getScopedIn(idx);
    const outs = getScopedOut(idx);
    document.getElementById('inCnt').textContent = ins.length + ' 条';
    document.getElementById('outCnt').textContent = outs.length + ' 条';
    document.getElementById('inList').innerHTML = renderRelList(ins, '无上游调用者（可能是程序入口、未被当前产品使用的共享 API，或外部 C 宏触发）');
    document.getElementById('outList').innerHTML = renderRelList(outs, '无下游仓库内调用（仅调用 LVGL / libc / FreeType / POSIX 外部库）');

    document.getElementById('downTree').innerHTML = buildTreeHtml(idx, true, state.downDepth);
    document.getElementById('upTree').innerHTML = buildTreeHtml(idx, false, state.upDepth);
  }

  function selectNode(idx, pushHist){
    if(idx == null || idx < 0 || idx >= nodes.length) return;
    if(pushHist && state.history[state.histPos] !== idx){
      state.history = state.history.slice(0, state.histPos + 1);
      state.history.push(idx);
      state.histPos = state.history.length - 1;
    }
    state.selected = idx;
    renderFnList();
    renderDetail();
    const selEl = fnListEl.querySelector('.fitem.on');
    if(selEl) selEl.scrollIntoView({block: 'nearest'});
  }

  function jumpToFnId(fnId, scrollToExplorer){
    const idx = idToIdx[fnId];
    if(idx == null) return;
    const n = nodes[idx];
    if(PRODUCTS.has(n.layer) && state.scope !== 'all' && state.scope !== n.layer){
      setScope(n.layer);
    } else if(!nodeInScope(n, state.scope)){
      setScope('all');
    }
    if(state.layer !== 'all' && state.layer !== n.layer){
      setLayer('all');
    }
    if(state.file !== 'all' && state.file !== n.file){
      state.file = 'all';
      fileSelect.value = 'all';
    }
    selectNode(idx, true);
    if(scrollToExplorer){
      document.getElementById('sec-explorer').scrollIntoView({behavior: 'smooth', block: 'start'});
    }
  }

  function setScope(sc){
    state.scope = sc;
    document.querySelectorAll('#scopeBtns button').forEach(b => b.classList.toggle('on', b.getAttribute('data-scope') === sc));
    rebuildFileSelect();
    renderFnList();
    renderDetail();
  }
  function setLayer(ly){
    state.layer = ly;
    document.querySelectorAll('#layerBtns button').forEach(b => b.classList.toggle('on', b.getAttribute('data-layer') === ly));
    rebuildFileSelect();
    renderFnList();
  }

  document.getElementById('scopeBtns').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-scope]');
    if(b) setScope(b.getAttribute('data-scope'));
  });
  document.getElementById('layerBtns').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-layer]');
    if(b) setLayer(b.getAttribute('data-layer'));
  });
  fileSelect.addEventListener('change', () => {
    state.file = fileSelect.value;
    renderFnList();
  });
  document.getElementById('fnSearch').addEventListener('input', (e) => {
    state.query = e.target.value;
    renderFnList();
  });

  document.getElementById('btnBack').addEventListener('click', () => {
    if(state.histPos > 0){
      state.histPos--;
      selectNode(state.history[state.histPos], false);
    }
  });
  document.getElementById('btnFwd').addEventListener('click', () => {
    if(state.histPos < state.history.length - 1){
      state.histPos++;
      selectNode(state.history[state.histPos], false);
    }
  });

  document.getElementById('viewTabs').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-vtab]');
    if(!b) return;
    state.vtab = b.getAttribute('data-vtab');
    document.querySelectorAll('#viewTabs button').forEach(x => x.classList.toggle('on', x === b));
    document.getElementById('pane-io').style.display = state.vtab === 'io' ? 'grid' : 'none';
    document.getElementById('pane-down').style.display = state.vtab === 'down' ? 'block' : 'none';
    document.getElementById('pane-up').style.display = state.vtab === 'up' ? 'block' : 'none';
  });

  document.getElementById('downDepthBtns').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-d]');
    if(!b) return;
    state.downDepth = Number(b.getAttribute('data-d'));
    document.querySelectorAll('#downDepthBtns button').forEach(x => x.classList.toggle('on', x === b));
    document.getElementById('downTree').innerHTML = buildTreeHtml(state.selected, true, state.downDepth);
  });
  document.getElementById('upDepthBtns').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-d]');
    if(!b) return;
    state.upDepth = Number(b.getAttribute('data-d'));
    document.querySelectorAll('#upDepthBtns button').forEach(x => x.classList.toggle('on', x === b));
    document.getElementById('upTree').innerHTML = buildTreeHtml(state.selected, false, state.upDepth);
  });

  /* Click handling for [data-jump], [data-tgl], [data-fn] */
  document.body.addEventListener('click', (e) => {
    const tgl = e.target.closest('[data-tgl]');
    if(tgl){
      const child = tgl.parentElement.nextElementSibling;
      if(child && child.classList.contains('tchild')){
        const shown = child.style.display !== 'none';
        child.style.display = shown ? 'none' : 'block';
        tgl.textContent = shown ? '+' : '−';
      }
      return;
    }
    const j = e.target.closest('[data-jump]');
    if(j){
      selectNode(Number(j.getAttribute('data-jump')), true);
      return;
    }
    const f = e.target.closest('[data-fn]');
    if(f){
      jumpToFnId(f.getAttribute('data-fn'), true);
    }
  });

  /* 07 Section IPC Matrix */
  let ipcKind = 'all';
  let ipcQ = '';
  const ipcBody = document.getElementById('ipcMatrixBody');
  const ipcCount = document.getElementById('ipcCount');

  function fmtCell(sub){
    if(!sub) return '<span class="hint">—</span>';
    return '<button class="fn-link" data-fn="' + esc(sub.cb_id) + '">' + esc(sub.cb_name) + '</button> <span class="hint">:' + sub.line + '</span>';
  }
  function renderIpcMatrix(){
    const q = ipcQ.trim().toLowerCase();
    const rows = ipcMatrix.filter(r => {
      if(ipcKind !== 'all' && r.kind !== ipcKind) return false;
      if(!q) return true;
      const hay = (r.msg + ' ' + r.slot + ' ' + (r.zk?.cb_name || '') + ' ' + (r.bs?.cb_name || '') + ' ' + (r.rg?.cb_name || '')).toLowerCase();
      return hay.includes(q);
    });
    ipcCount.textContent = '显示 ' + rows.length + ' / ' + ipcMatrix.length + ' 条';
    ipcBody.innerHTML = rows.map(r =>
      '<tr>' +
      '<td><span class="eb ' + (r.kind === 'notify' ? 'ipc' : 'call') + '">' + (r.kind === 'notify' ? '通知' : '响应') + '</span></td>' +
      '<td><code>' + esc(r.msg) + '</code><div class="hint">' + esc(r.slot) + '</div></td>' +
      '<td>' + fmtCell(r.zk) + '</td>' +
      '<td>' + fmtCell(r.bs) + '</td>' +
      '<td>' + fmtCell(r.rg) + '</td>' +
      '</tr>'
    ).join('');
  }
  document.getElementById('ipcKindBtns').addEventListener('click', (e) => {
    const b = e.target.closest('button[data-ik]');
    if(!b) return;
    ipcKind = b.getAttribute('data-ik');
    document.querySelectorAll('#ipcKindBtns button').forEach(x => x.classList.toggle('on', x === b));
    renderIpcMatrix();
  });
  document.getElementById('ipcFilter').addEventListener('input', (e) => {
    ipcQ = e.target.value;
    renderIpcMatrix();
  });

  /* Init */
  rebuildFileSelect();
  renderIpcMatrix();
  selectNode(state.selected, true);
})();
</script>
</body>
</html>
"""


if __name__ == "__main__":
    raise SystemExit(main())
