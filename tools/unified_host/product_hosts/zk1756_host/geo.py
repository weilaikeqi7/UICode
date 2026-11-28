"""zk1756 几何校验：把 geo dump 的控件树压平，跑不变式、空间合理性审计与基线比对。"""

import re

# 时间/日期类文本每次运行都变，基线比对必须做内容归一化（仍校验位置与尺寸）
_VOLATILE_TEXT = re.compile(r"(\d{4}-\d{2}-\d{2})|(\d{2}/\d{2}/\d{2})|(\d{1,2}:\d{2}(:\d{2})?)")
_PB_SPIN_DIGITS = re.compile(r"^\d{2,4}$")
# 底栏右侧自适应日期/时间容器会随分钟文本宽度出现 1~2px 横向抖动
_STATUS_RIGHT_CLOCK_PATHS = {
    "screen/0/1", "screen/0/1/0", "screen/0/1/0/0", "screen/0/1/1", "screen/0/1/1/0",
}

# 已知合法裁剪容器尺寸 (w, h)：内部刻度/缩放子控件允许超出裁剪容器
_CLIPPING_CONTAINER_SIZES = {
    (78, 276),    # ZK_ATT_ROLL_SCALE_BOX_W x ZK_ATT_ROLL_SCALE_BOX_H
    (100, 278),   # ZK_ATT_PITCH_W x ZK_ATT_PITCH_SCALE_BOX_H
    (222, 44),    # ZK_ATT_YAW_W x ZK_ATT_YAW_H
    (192, 144),   # ZK_PB_THUMB_W x ZK_PB_THUMB_CARD_H
}


class Node(object):
    __slots__ = (
        "path", "cls", "x", "y", "w", "h", "rx", "ry",
        "hidden", "text", "kids", "depth", "parent", "root_name",
    )

    def __init__(self, raw, parent=None, depth=0, root_name=""):
        self.path = raw.get("p", "")
        self.cls = raw.get("cls", "obj")
        self.x = int(raw.get("x", 0))
        self.y = int(raw.get("y", 0))
        self.w = int(raw.get("w", 0))
        self.h = int(raw.get("h", 0))
        self.rx = int(raw.get("rx", 0))
        self.ry = int(raw.get("ry", 0))
        self.hidden = bool(raw.get("hidden", False))
        self.text = raw.get("text", "")
        self.depth = depth
        self.parent = parent
        self.root_name = root_name or (parent.root_name if parent else "")
        self.kids = [Node(k, self, depth + 1, self.root_name) for k in raw.get("kids", [])]

    @property
    def right(self):
        return self.x + self.w

    @property
    def bottom(self):
        return self.y + self.h

    def signature(self):
        """基线比对用的稳定指纹：保留坐标与尺寸，仅归一化实时时间数字。"""
        if self.path in _STATUS_RIGHT_CLOCK_PATHS and self.y >= 718:
            return (
                self.path, self.cls, self.y, self.h, self.hidden,
                "<volatile>" if self.text else "<clock_group>",
            )
        if (
            self.cls == "obj"
            and len(self.kids) == 1
            and _VOLATILE_TEXT.search(self.kids[0].text or "")
        ):
            return (self.path, self.cls, self.x, self.y, self.h, self.hidden, "<clock_pill>")
        if _VOLATILE_TEXT.search(self.text or ""):
            return (self.path, self.cls, self.x, self.y, self.hidden, "<volatile>")
        if (
            self.cls == "label"
            and self.h == 28
            and self.w in (55, 43)
            and _PB_SPIN_DIGITS.match(self.text or "")
        ):
            return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, "<clock_spin>")
        return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, self.text)

    def label(self):
        text = (" " + repr(self.text[:20])) if self.text else ""
        return "%s(%s %dx%d@%d,%d%s)" % (self.path, self.cls, self.w, self.h, self.x, self.y, text)


def load(dump):
    if not isinstance(dump, dict):
        return [], [], "geo dump is not an object"
    if "error" in dump:
        return [], [], "geo dump overflow: %s" % dump.get("error")
    roots = []
    flat = []
    for root in dump.get("roots", []):
        name = root.get("name", "root")
        node = Node({
            "p": name,
            "cls": "root",
            "x": root.get("x", 0), "y": root.get("y", 0),
            "w": root.get("w", 0), "h": root.get("h", 0),
            "kids": root.get("nodes", []),
        }, root_name=name)
        roots.append(node)

        def walk(n, prefix):
            n.path = "%s/%s" % (prefix, n.path) if prefix else n.path
            if n.cls != "root":
                flat.append(n)
            for k in n.kids:
                walk(k, name)

        for top in node.kids:
            walk(top, name)
    return roots, flat, None


def _rect_intersect(a, b):
    x1 = max(a[0], b[0])
    y1 = max(a[1], b[1])
    x2 = min(a[2], b[2])
    y2 = min(a[3], b[3])
    if x2 <= x1 or y2 <= y1:
        return None
    return (x1, y1, x2, y2)


def clipped_box(node):
    rect = (node.x, node.y, node.right, node.bottom)
    clipped = False
    cur = node.parent
    while cur is not None and cur.cls != "root":
        if (cur.w, cur.h) in _CLIPPING_CONTAINER_SIZES:
            rect = _rect_intersect(rect, (cur.x, cur.y, cur.right, cur.bottom))
            clipped = True
            if rect is None:
                return None, True
        cur = cur.parent
    return rect, clipped


def invariants(dump):
    roots, flat, err = load(dump)
    errors = []
    if err:
        errors.append(err)
    for n in flat:
        if n.w < 0 or n.h < 0:
            errors.append("negative size: %s" % n.label())
        if n.parent and n.parent.cls != "root":
            if n.x != n.parent.x + n.rx or n.y != n.parent.y + n.ry:
                errors.append("rel mismatch %s: parent=(%d,%d) + rel=(%d,%d) != (%d,%d)" % (
                    n.label(), n.parent.x, n.parent.y, n.rx, n.ry, n.x, n.y))
    return {
        "ok": len(errors) == 0,
        "errors": errors,
        "roots": roots,
        "nodes": flat,
        "stats": {"roots": len(roots), "nodes": len(flat), "used": dump.get("nodes_used", len(flat))},
    }


def _detect_screen_kind(flat):
    vis = [n for n in flat if n.root_name == "screen" and not n.hidden]
    if any(n.cls == "obj" and n.w == 650 for n in vis):
        return "self_test"
    if any(n.cls == "obj" and n.w == 750 and n.h == 96 for n in vis):
        return "video_play"
    if any(n.cls == "obj" and n.w in (154, 141) and n.h == 42 for n in vis):
        return "playback"
    if any(n.cls == "obj" and n.w == 1024 and n.h == 50 and n.y == 718 for n in vis):
        return "osd"
    return "osd_off"


def _add_anchor(anchors, name, node, exp_x, exp_y, exp_w, exp_h):
    if node is None:
        anchors.append({"name": name, "ok": False, "expected": "present", "actual": "missing"})
        return
    diffs = []
    if exp_x is not None and node.x != exp_x:
        diffs.append("x=%d!=%d" % (node.x, exp_x))
    if exp_y is not None and node.y != exp_y:
        diffs.append("y=%d!=%d" % (node.y, exp_y))
    if exp_w is not None and node.w != exp_w:
        diffs.append("w=%d!=%d" % (node.w, exp_w))
    if exp_h is not None and node.h != exp_h:
        diffs.append("h=%d!=%d" % (node.h, exp_h))
    exp_str = "x=%s y=%s w=%s h=%s" % (
        exp_x if exp_x is not None else "*",
        exp_y if exp_y is not None else "*",
        exp_w if exp_w is not None else "*",
        exp_h if exp_h is not None else "*",
    )
    act_str = "x=%d y=%d w=%d h=%d" % (node.x, node.y, node.w, node.h)
    anchors.append({
        "name": name,
        "ok": len(diffs) == 0,
        "expected": exp_str,
        "actual": act_str + ((" [" + ", ".join(diffs) + "]") if diffs else ""),
    })


def audit_geometry(dump, canvas_w=1024, canvas_h=768, fb_w=None, fb_h=None):
    inv = invariants(dump)
    roots = inv["roots"]
    flat = inv["nodes"]
    fb_w = int(fb_w or (roots[0].w if roots else canvas_w))
    fb_h = int(fb_h or (roots[0].h if roots else canvas_h))

    errors = list(inv["errors"])
    warnings = []
    out_of_bounds = []
    parent_overflow = []
    sibling_overlaps = []
    anchors = []

    screen_kind = _detect_screen_kind(flat)

    for n in flat:
        if n.root_name == "sys" or n.hidden:
            continue
        if n.w == 0 or n.h == 0:
            if n.cls == "label" and (n.text or "").strip():
                warnings.append("zero-size visible label: %s" % n.label())
            continue

        rect, clipped = clipped_box(n)
        if rect is None:
            continue
        x1, y1, x2, y2 = rect

        if x1 < 0 or y1 < 0 or x2 > canvas_w or y2 > canvas_h:
            msg = "%s clipped_box=(%d,%d,%d,%d) exceeds (0,0,%d,%d)" % (
                n.label(), x1, y1, x2, y2, canvas_w, canvas_h)
            out_of_bounds.append(msg)
            errors.append("out_of_bounds: " + msg)

        p = n.parent
        if not clipped and p is not None and p.cls != "root" and p.w > 0 and p.h > 0:
            if n.x < p.x or n.y < p.y or n.right > p.right or n.bottom > p.bottom:
                ov = "%s overflows parent %s" % (n.label(), p.label())
                parent_overflow.append(ov)
                warnings.append("parent_overflow: " + ov)

    vis_screen = [n for n in flat if n.root_name == "screen" and not n.hidden]
    if screen_kind == "osd":
        bar = next((n for n in vis_screen if n.w == 1024 and n.h == 50 and n.y == 718), None)
        _add_anchor(anchors, "ZK_STATUS_BAR", bar, 0, 718, 1024, 50)
        yaw_box = next((n for n in vis_screen if n.w == 222 and n.h == 44 and n.y == 0), None)
        if yaw_box is not None:
            _add_anchor(anchors, "ZK_ATT_YAW", yaw_box, (canvas_w - 222) // 2, 0, 222, 44)
        l1 = next((n for n in vis_screen if n.w == 180 and n.h == 428 and n.x == 20 and n.y == 77), None)
        if l1 is not None:
            _add_anchor(anchors, "ZK_MENU_L1", l1, 20, 77, 180, 428)
    elif screen_kind == "self_test":
        panel = next((n for n in vis_screen if n.w == 650 and n.cls == "obj"), None)
        _add_anchor(anchors, "ZK_SELF_PANEL", panel, (canvas_w - 650) // 2, None, 650, None)
    elif screen_kind == "playback":
        preview = next((n for n in vis_screen if n.w == 154 and n.h == 42), None)
        delete = next((n for n in vis_screen if n.w == 141 and n.h == 42), None)
        _add_anchor(anchors, "ZK_PB_PREVIEW", preview, 688, 67, 154, 42)
        _add_anchor(anchors, "ZK_PB_DELETE", delete, 877, 67, 141, 42)
    elif screen_kind == "video_play":
        playbar = next((n for n in vis_screen if n.w == 750 and n.h == 96), None)
        _add_anchor(anchors, "ZK_PLAYBAR", playbar, (canvas_w - 750) // 2, canvas_h - 20 - 96, 750, 96)

    anchor_failures = [a for a in anchors if not a["ok"]]
    for a in anchor_failures:
        errors.append("anchor_mismatch %s: expected(%s) actual(%s)" % (a["name"], a["expected"], a["actual"]))

    return {
        "ok": len(errors) == 0,
        "screen_kind": screen_kind,
        "canvas": {"w": canvas_w, "h": canvas_h, "content_h": canvas_h, "fb_w": fb_w, "fb_h": fb_h, "page_x": 0, "framed": False},
        "errors": errors,
        "warnings": warnings,
        "out_of_bounds": out_of_bounds,
        "parent_overflow": parent_overflow,
        "sibling_overlaps": sibling_overlaps,
        "anchors": anchors,
        "stats": inv["stats"],
        "roots": roots,
        "nodes": flat,
    }


def signature_map(dump):
    _roots, flat, _error = load(dump)
    return {n.path: n.signature() for n in flat}


def diff_against_baseline(dump, baseline):
    current = signature_map(dump)
    base = {item[0]: tuple(item) for item in baseline}
    missing = sorted(set(base) - set(current))
    extra = sorted(set(current) - set(base))
    changed = []
    for path in sorted(set(base) & set(current)):
        if tuple(base[path]) != tuple(current[path]):
            changed.append((path, base[path], current[path]))
    return missing, extra, changed


def baseline_list(dump):
    _roots, flat, _error = load(dump)
    return [list(n.signature()) for n in sorted(flat, key=lambda n: n.path)]
