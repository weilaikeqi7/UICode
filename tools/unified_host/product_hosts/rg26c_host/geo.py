"""rg26c 几何校验：把 geo dump 的控件树压平，跑不变式、空间合理性审计与基线比对。

包含两级能力：
  1) invariants(dump) / diff_against_baseline(dump, baseline)：
     用于严格零容差像素回归（保持与现有 baseline/*.json 格式完全兼容）。
  2) audit_geometry(dump, canvas_w, canvas_h, fb_w, fb_h)：
     面向对象的位置与大小"合理性体检"——
       - 坐标自洽 (x == parent.x + rx, y == parent.y + ry)
       - 裁剪视口感知的画布/内容区越界检查 (out_of_bounds)
       - 非裁剪父容器溢出检查 (parent_overflow)
       - 同层可见控件碰撞/重叠检查 (sibling_overlaps) + 菜单/俯仰尺互斥检查
       - layout_metrics.h 关键锚点尺寸与坐标核对 (anchor_checks)
"""

import re

# 时间/日期类文本每次运行都变（HUD 时钟精确到秒），基线比对必须把它归一化
_VOLATILE_TEXT = re.compile(r"(\d{4}-\d{2}-\d{2})|(\d{1,2}:\d{2}(:\d{2})?)")
_CLOCK_TEXT_ONLY = re.compile(r"^\d{4}-\d{2}-\d{2}\s+\d{2}:\d{2}:\d{2}$")
_PB_SPIN_PATHS = {
    "screen/0/0/0/0/0/2/0/0/2/1",
    "screen/0/0/0/0/0/4/0/0/4/1",
    "screen/0/0/0/0/0/6/0/0/6/1",
    "screen/0/0/0/0/0/8/0/0/8/1",
    "screen/0/0/0/0/0/10/0/0/10/1",
}
_PB_SPIN_DIGITS = re.compile(r"^\d{2,4}$")

# 已知合法裁剪容器尺寸 (w, h)：内部滚动/旋转控件允许大于裁剪框
_CLIPPING_CONTAINER_SIZES = {
    (120, 392),   # RG_ROLL_BOX_W/H, RG_PITCH_BOX_W/H
    (48, 400),    # RG_MENU_ICON_SIZE x RG_MENU_SLOTS_BOX_H (环形槽位框)
    (204, 153),   # RG_PB_THUMB_W x RG_PB_THUMB_IMG_H (缩略图圆角裁剪卡)
    (960, 48),    # RG_FRAME_BOTTOM_H 底条；49px 按下态图标按父容器 48px 裁剪
}


def normalize_text(text):
    if not text:
        return ""
    return "<time>" if _VOLATILE_TEXT.search(text) else text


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
        """基线比对用的稳定指纹：只保留布局与可见文本。"""
        if _VOLATILE_TEXT.search(self.text or ""):
            return (self.path, self.cls, self.x, self.y, self.hidden, "<volatile>")
        if (
            self.cls == "label"
            and self.w == 60
            and self.path in _PB_SPIN_PATHS
            and _PB_SPIN_DIGITS.match(self.text or "")
        ):
            return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, "<clock_spin>")
        return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, self.text)

    def label(self):
        text = (" " + repr(self.text[:20])) if self.text else ""
        return "%s(%s %dx%d@%d,%d%s)" % (self.path, self.cls, self.w, self.h, self.x, self.y, text)


def load(dump):
    """dump: ui_sim_geo_dump_json 的解析结果。返回 (roots, nodes_flat, error)。"""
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
            n.path = prefix + "/" + n.path
            flat.append(n)
            for k in n.kids:
                walk(k, n.path)

        for child in node.kids:
            walk(child, name)
    return roots, flat, None


def invariants(dump):
    """返回 dict：errors(硬失败)、stats(统计)、overflow(溢出明细，最多 20 条)。"""
    roots, flat, error = load(dump)
    result = {"errors": [], "stats": {}, "overflow": [], "roots": roots, "nodes": flat}
    if error:
        result["errors"].append(error)
        return result

    result["stats"]["nodes"] = len(flat)
    result["stats"]["roots"] = [(r.path, r.w, r.h) for r in roots]

    seen = set()
    for node in flat:
        if node.path in seen:
            result["errors"].append("duplicate path %s" % node.path)
        seen.add(node.path)

    abs_bad = 0
    negative_size = 0
    zero_size = 0
    off_canvas = []
    overflow = []

    for root in roots:
        for node in list(_descendants(root)):
            if node.w < 0 or node.h < 0:
                negative_size += 1
                result["errors"].append("negative size %s" % node.label())
            elif node.w == 0 or node.h == 0:
                zero_size += 1
            parent = node.parent
            if parent is not None:
                if node.rx != node.x - parent.x or node.ry != node.y - parent.y:
                    abs_bad += 1
                    result["errors"].append(
                        "abs/rel mismatch %s rx=%d exp=%d ry=%d exp=%d" % (
                            node.label(), node.rx, node.x - parent.x, node.ry, node.y - parent.y))
                if node.x < parent.x or node.y < parent.y or node.right > parent.right or node.bottom > parent.bottom:
                    overflow.append(node.label() + " > " + parent.label())
            if node.right <= root.x or node.bottom <= root.y or node.x >= root.right or node.y >= root.bottom:
                off_canvas.append(node.label())

    result["stats"]["abs_mismatch"] = abs_bad
    result["stats"]["negative_size"] = negative_size
    result["stats"]["zero_size"] = zero_size
    result["stats"]["off_canvas"] = len(off_canvas)
    result["stats"]["overflow"] = len(overflow)
    result["off_canvas"] = off_canvas[:20]
    result["overflow"] = overflow[:20]
    return result


def _rect_intersect(a, b):
    x1 = max(a[0], b[0])
    y1 = max(a[1], b[1])
    x2 = min(a[2], b[2])
    y2 = min(a[3], b[3])
    if x2 <= x1 or y2 <= y1:
        return None
    return (x1, y1, x2, y2)


def _is_clipping_node(node):
    return (node.w, node.h) in _CLIPPING_CONTAINER_SIZES


def clipped_box(node):
    """返回节点经祖先裁剪视口裁剪后的真实屏幕可见矩形 (x1, y1, x2, y2)。"""
    rect = (node.x, node.y, node.right, node.bottom)
    cur = node.parent
    is_clipped = False
    while cur is not None and cur.cls != "root":
        if _is_clipping_node(cur):
            is_clipped = True
            rect = _rect_intersect(rect, (cur.x, cur.y, cur.right, cur.bottom))
            if rect is None:
                return None, True
        cur = cur.parent
    return rect, is_clipped


_clipped_box = clipped_box


def _detect_screen_kind(flat, canvas_w, content_h):
    """根据特征控件识别当前活动屏幕：osd / self_test / playback / video_play。"""
    visible = [n for n in flat if n.root_name == "screen" and not n.hidden]
    for n in visible:
        if n.w == 650 and n.cls == "obj":
            return "self_test"
        if n.w == 750 and n.h == 96 and n.cls == "obj":
            return "video_play"
        if n.w == 224 and n.h == 40 and n.cls == "obj":
            return "osd"
    for n in visible:
        if n.w == 176 and n.h == 36:
            return "playback"
    return "unknown"


def _add_anchor(anchors, name, node, exp_x=None, exp_y=None, exp_w=None, exp_h=None):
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
    """全面审计界面空间位置与尺寸合理性，返回结构化报告 dict。"""
    inv = invariants(dump)
    roots = inv["roots"]
    flat = inv["nodes"]
    fb_w = int(fb_w or (roots[0].w if roots else canvas_w))
    fb_h = int(fb_h or (roots[0].h if roots else canvas_h))
    framed_mode = (canvas_w == 960 and canvas_h == 720)
    content_h = (canvas_h - 48) if framed_mode else canvas_h
    page_x = ((fb_w - canvas_w) // 2) if framed_mode else 0

    errors = list(inv["errors"])
    warnings = []
    out_of_bounds = []
    parent_overflow = []
    sibling_overlaps = []
    anchors = []

    screen_kind = _detect_screen_kind(flat, canvas_w, content_h)

    # 1. 可见节点边界与父容器溢出审计（跳过 sys 系统层）
    for n in flat:
        if n.root_name == "sys" or n.hidden:
            continue
        if n.w == 0 or n.h == 0:
            if n.cls == "label" and (n.text or "").strip():
                warnings.append("zero-size visible label: %s" % n.label())
            continue

        rect, clipped = _clipped_box(n)
        if rect is None:
            continue
        x1, y1, x2, y2 = rect

        if n.root_name == "screen":
            bx1, by1, bx2, by2 = page_x, 0, page_x + canvas_w, content_h
        else:
            bx1, by1, bx2, by2 = 0, 0, fb_w, fb_h

        # screen/0 本身允许是 page 根容器，检查是否在 [page_x..page_x+canvas_w, 0..content_h]
        if x1 < bx1 or y1 < by1 or x2 > bx2 or y2 > by2:
            msg = "%s clipped_box=(%d,%d,%d,%d) exceeds (%d,%d,%d,%d)" % (
                n.label(), x1, y1, x2, y2, bx1, by1, bx2, by2)
            out_of_bounds.append(msg)
            errors.append("out_of_bounds: " + msg)

        # 父容器溢出（非裁剪容器、且非根层）
        p = n.parent
        if not clipped and p is not None and p.cls != "root" and p.w > 0 and p.h > 0:
            if n.x < p.x or n.y < p.y or n.right > p.right or n.bottom > p.bottom:
                ov = "%s overflows parent %s" % (n.label(), p.label())
                parent_overflow.append(ov)
                warnings.append("parent_overflow: " + ov)

    # 2. 同层可见兄弟碰撞检查（排除仅作为容器底层的全屏/半透明背景或同槽切换图标）
    by_parent = {}
    for n in flat:
        if n.root_name == "sys" or n.hidden or n.w <= 0 or n.h <= 0:
            continue
        if n.parent is not None:
            by_parent.setdefault(n.parent, []).append(n)

    for parent, kids in by_parent.items():
        # 若父节点是 screen/0 (page)，同一时间同层互斥的控件不应重叠
        if len(kids) < 2:
            continue
        for i in range(len(kids)):
            a = kids[i]
            ra, _ = _clipped_box(a)
            if ra is None:
                continue
            for j in range(i + 1, len(kids)):
                b = kids[j]
                rb, _ = _clipped_box(b)
                if rb is None:
                    continue
                inter = _rect_intersect(ra, rb)
                if inter is None:
                    continue
                iw = inter[2] - inter[0]
                ih = inter[3] - inter[1]
                if iw <= 0 or ih <= 0:
                    continue
                # 已知例外：osd_view 中 range_icon(10,131) 与 range_countdown_box(10,131) 共享测距图标位置
                if (a.x == page_x + 10 and a.y == 131 and b.x == page_x + 10 and b.y == 131):
                    continue
                # 已知例外：缩略图卡片内铺满父卡片的 image 上叠放时长角标 label
                if ((a.cls == "image" and a.w == parent.w and a.h == parent.h and b.cls == "label") or
                        (b.cls == "image" and b.w == parent.w and b.h == parent.h and a.cls == "label")):
                    continue
                # 已知例外：top 边条 key_image 内居中 key_label（父子关系已排除，此处仅兄弟）
                msg = "%s <-> %s overlap (%dx%d@%d,%d)" % (
                    a.label(), b.label(), iw, ih, inter[0], inter[1])
                sibling_overlaps.append(msg)
                warnings.append("sibling_overlap: " + msg)

    # 3. layout_metrics.h 关键锚点核对
    vis_screen = [n for n in flat if n.root_name == "screen" and not n.hidden]
    vis_top = [n for n in flat if n.root_name == "top" and not n.hidden]

    if framed_mode and fb_w == 1280:
        left_bar = next((n for n in vis_top if n.x == 0 and n.y == 0 and n.w == 160 and n.h == 720), None)
        right_bar = next((n for n in vis_top if n.x == 1120 and n.y == 0 and n.w == 160 and n.h == 720), None)
        bottom_bar = next((n for n in vis_top if n.x == 160 and n.y == 672 and n.w == 960 and n.h == 48), None)
        _add_anchor(anchors, "RG_FRAME_LEFT_BAR", left_bar, 0, 0, 160, 720)
        _add_anchor(anchors, "RG_FRAME_RIGHT_BAR", right_bar, 1120, 0, 160, 720)
        _add_anchor(anchors, "RG_FRAME_BOTTOM_BAR", bottom_bar, 160, 672, 960, 48)

    if screen_kind == "osd":
        time_box = next((n for n in vis_screen if n.w == 224 and n.h == 40), None)
        _add_anchor(anchors, "RG_TIME_BOX", time_box, page_x + 10, 10, 224, 40)

        state_box = next((n for n in vis_screen if n.y == 10 and n.h == 40 and n.right == page_x + canvas_w - 10), None)
        _add_anchor(anchors, "RG_STATE_BOX", state_box, None, 10, None, 40)

        azimuth_box = next((n for n in vis_screen if n.cls == "obj" and n.w == 104 and n.h == 32), None)
        if azimuth_box is not None:
            _add_anchor(anchors, "RG_AZIMUTH_BOX", azimuth_box, None, 60, 104, 32)

        roll_box = next((n for n in vis_screen if n.x == page_x + 10 and n.y == 182 and n.w == 120), None)
        if roll_box is not None:
            _add_anchor(anchors, "RG_ROLL_BOX", roll_box, page_x + 10, 182, 120, 392)
            roll_label = next((n for n in vis_screen if n.cls == "label" and n.x == page_x + 10 and n.y == 594 and n.w == 104), None)
            _add_anchor(anchors, "RG_ROLL_LABEL", roll_label, page_x + 10, 594, 104, 32)

        slots_box = next((n for n in vis_screen if n.w == 48 and n.h == 400), None)
        pitch_box = next((n for n in vis_screen if n.x == page_x + canvas_w - 130 and n.y == 182 and n.w == 120), None)
        if slots_box is not None:
            _add_anchor(anchors, "RG_MENU_SLOTS_BOX", slots_box, None, None, 48, 400)
            if pitch_box is not None:
                errors.append("menu_open_conflict: pitch_box visible while top menu slots_box is open")
        elif pitch_box is not None:
            _add_anchor(anchors, "RG_PITCH_BOX", pitch_box, page_x + canvas_w - 130, 182, 120, 392)
            pitch_label = next((n for n in vis_screen if n.cls == "label" and n.right == page_x + canvas_w - 10 and n.y == 594 and n.w == 104), None)
            _add_anchor(anchors, "RG_PITCH_LABEL", pitch_label, page_x + canvas_w - 114, 594, 104, 32)

        # 若 L2 子菜单打开，检查其右对齐偏移 (-80) 与 Y (182)
        submenu_box = next((n for n in vis_screen if n.y == 182 and n.right == page_x + canvas_w - 80 and n.w >= 200), None)
        if submenu_box is not None:
            _add_anchor(anchors, "RG_SUBMENU_BOX", submenu_box, None, 182, None, None)

        rec_box = next((n for n in vis_top if n.w == 114 and n.h == 30), None)
        if rec_box is not None:
            _add_anchor(anchors, "RG_RECORD_BOX", rec_box, 170 if framed_mode else 10, 71, 114, 30)

    elif screen_kind == "self_test":
        panel = next((n for n in vis_screen if n.w == 650 and n.cls == "obj"), None)
        exp_x = page_x + (canvas_w - 650) // 2
        _add_anchor(anchors, "RG_SELF_PANEL", panel, exp_x, None, 650, None)

    elif screen_kind == "playback":
        exp_fy = 16 if framed_mode else 28
        mode_play = next((n for n in vis_screen if n.w == 176 and n.h == 36 and n.right == page_x + canvas_w - 200), None)
        mode_del = next((n for n in vis_screen if n.w == 176 and n.h == 36 and n.right == page_x + canvas_w - 16), None)
        _add_anchor(anchors, "RG_PB_BTN_MODE_PLAY", mode_play, None, exp_fy + 7, 176, 36)
        _add_anchor(anchors, "RG_PB_BTN_MODE_DEL", mode_del, None, exp_fy + 7, 176, 36)

    elif screen_kind == "video_play":
        playbar = next((n for n in vis_screen if n.w == 750 and n.h == 96), None)
        _add_anchor(anchors, "RG_PLAYBAR", playbar, page_x + (canvas_w - 750) // 2, content_h - 20 - 96, 750, 96)

    anchor_failures = [a for a in anchors if not a["ok"]]
    for a in anchor_failures:
        errors.append("anchor_mismatch %s: expected(%s) actual(%s)" % (a["name"], a["expected"], a["actual"]))

    return {
        "ok": len(errors) == 0,
        "screen_kind": screen_kind,
        "canvas": {"w": canvas_w, "h": canvas_h, "content_h": content_h, "fb_w": fb_w, "fb_h": fb_h, "page_x": page_x, "framed": framed_mode},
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


def _descendants(node):
    for kid in node.kids:
        yield kid
        for sub in _descendants(kid):
            yield sub


def find(dump_nodes, predicate):
    return [n for n in dump_nodes if predicate(n)]


def by_text(nodes, text):
    return [n for n in nodes if text in (n.text or "")]


def signature_map(dump):
    """path -> signature，用于零容差基线比对。"""
    _roots, flat, _error = load(dump)
    return {n.path: n.signature() for n in flat}


def diff_against_baseline(dump, baseline):
    """返回 (missing, extra, changed) 三个列表；changed 元素是 (path, 旧, 新)。"""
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
    """dump -> 可 JSON 序列化的基线条目列表（按 path 排序）。"""
    _roots, flat, _error = load(dump)
    return [list(n.signature()) for n in sorted(flat, key=lambda n: n.path)]
