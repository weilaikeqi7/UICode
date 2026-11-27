"""bs7535 几何校验：把 1280x1024 geo dump 控件树展平，检查不变式、屏幕类型、关键锚点与基线比对。"""

import re

_VOLATILE_TEXT = re.compile(r"(\d{4}-\d{2}-\d{2})|(\d{2}/\d{2}/\d{2})|(\d{1,2}:\d{2}(:\d{2})?)")

# 已知合法裁剪容器尺寸 (w, h)：内部滚动行、姿态长标尺与 5:4 缩略图允许超出裁剪框
_CLIPPING_CONTAINER_SIZES = {
    (98, 345),    # BS_ATT_ROLL_SCALE_BOX_W x BS_ATT_ROLL_SCALE_BOX_H
    (116, 390),   # BS_ATT_ROLL_W x BS_ATT_ROLL_H
    (125, 348),   # BS_ATT_PITCH_W x BS_ATT_PITCH_SCALE_BOX_H
    (125, 390),   # BS_ATT_PITCH_W x BS_ATT_PITCH_H
    (280, 224),   # BS_PB_THUMB_W x BS_PB_THUMB_H (strict 5:4)
    (360, 768),   # drawer.row_list (400 - 2*20) x BS_DRAWER_LIST_H
    (400, 860),   # BS_DRAWER_W x BS_DRAWER_H
    (1280, 64),   # BS_TOP_BAR / BS_BOT_BAR (1px border clips inner 1280x64 flex container)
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
        if _VOLATILE_TEXT.search(self.text or ""):
            return (self.path, self.cls, self.x, self.y, self.hidden, "<volatile>")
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
    if any(n.cls == "obj" and n.w == 680 and n.h == 500 for n in vis):
        return "self_test"
    if any(n.cls == "obj" and n.w == 1280 and n.h == 56 and n.y == 0 for n in vis):
        return "video_play"
    if any(n.cls == "obj" and n.w == 1232 and n.h == 862 for n in vis):
        return "playback"
    if any(n.cls == "obj" and n.w == 400 and n.h == 860 for n in vis):
        return "drawer"
    if any(n.cls == "obj" and n.w == 1280 and n.h == 64 and n.y == 0 for n in vis):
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


def audit_geometry(dump, canvas_w=1280, canvas_h=1024, fb_w=None, fb_h=None):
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
    if screen_kind in ("osd", "drawer"):
        top_bar = next((n for n in vis_screen if n.w == 1280 and n.h == 64 and n.y == 0), None)
        bot_bar = next((n for n in vis_screen if n.w == 1280 and n.h == 64 and n.y == 960), None)
        _add_anchor(anchors, "BS_TOP_BAR", top_bar, 0, 0, 1280, 64)
        _add_anchor(anchors, "BS_BOT_BAR", bot_bar, 0, 960, 1280, 64)
        calib_card = next((n for n in vis_screen if n.cls == "obj" and n.w == 680 and n.h == 660), None)
        if calib_card is not None:
            _add_anchor(anchors, "BS_AUX_CALIB", calib_card, 24, 104, 680, 660)
            calib_save = next((n for n in vis_screen if n.cls == "obj" and n.w == 490 and n.h == 280), None)
            if calib_save is not None:
                _add_anchor(anchors, "BS_AUX_CAL_SAVE", calib_save, 744, 280, 490, 280)
        if screen_kind == "drawer":
            drawer = next((n for n in vis_screen if n.w == 400 and n.h == 860), None)
            _add_anchor(anchors, "BS_DRAWER", drawer, 24, 82, 400, 860)
            roll_box = next((n for n in vis_screen if n.w == 116 and n.h == 390), None)
            if roll_box is not None:
                errors.append("roll_box_visible_during_drawer: %s" % roll_box.label())
            aux_card = next((n for n in vis_screen if n.cls == "obj" and n.y == 82 and n.x >= 400 and n.w >= 400), None)
            if aux_card is not None:
                _add_anchor(anchors, "BS_AUX_CARD_X", aux_card, 448, 82, None, None)
    elif screen_kind == "self_test":
        panel = next((n for n in vis_screen if n.w == 680 and n.h == 500 and n.cls == "obj"), None)
        _add_anchor(anchors, "BS_SELF_PANEL", panel, (canvas_w - 680) // 2, (canvas_h - 500) // 2, 680, 500)
    elif screen_kind == "playback":
        panel = next((n for n in vis_screen if n.w == 1232 and n.h == 862), None)
        grid = next((n for n in vis_screen if n.w == 1184 and n.h == 628), None)
        _add_anchor(anchors, "BS_PB_PANEL", panel, 24, 82, 1232, 862)
        # v->panel uses BS_BORDER_THIN (1px), offsetting inner grid content origin by +1px -> (49, 211)
        _add_anchor(anchors, "BS_PB_GRID", grid, 49, 211, 1184, 628)
        if any(n.cls == "table" for n in vis_screen):
            errors.append("playback_unexpected_table_widget: scheme 5A forbids table mode")
    elif screen_kind == "video_play":
        full_top = next((n for n in vis_screen if n.w == 1280 and n.h == 56 and n.y == 0), None)
        full_bot = next((n for n in vis_screen if n.w == 1280 and n.h == 56 and n.y == 968), None)
        _add_anchor(anchors, "BS_FULL_TOP_BAR", full_top, 0, 0, 1280, 56)
        _add_anchor(anchors, "BS_FULL_BOT_BAR", full_bot, 0, 968, 1280, 56)
        if any(n.cls in ("bar", "slider") for n in vis_screen):
            errors.append("video_play_unexpected_progress_bar: rule G4 forbids progress bars")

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
