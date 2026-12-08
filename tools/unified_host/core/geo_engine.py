"""Unified LVGL geometry parser, invariant checker, clipping auditor, and baseline diff."""

from __future__ import annotations

import re
from dataclasses import dataclass, field
from typing import Any, Callable

_VOLATILE_TEXT = re.compile(r"(\d{4}-\d{2}-\d{2})|(\d{2}/\d{2}/\d{2})|(\d{1,2}:\d{2}(:\d{2})?)")
_PB_SPIN_DIGITS = re.compile(r"^\d{2,4}$")


def normalize_text(text: str) -> str:
    if not text:
        return ""
    return "<time>" if _VOLATILE_TEXT.search(text) else text


@dataclass(frozen=True)
class GeoProfile:
    """Declarative product geometry rules."""

    name: str
    clipping_sizes: frozenset[tuple[int, int]] = frozenset()
    framed_canvas: tuple[int, int] = (960, 720)
    framed_top_h: int = 48
    pb_spin_paths: frozenset[str] = frozenset()
    pb_spin_w: tuple[int, ...] = ()
    pb_spin_h: int = 0
    status_clock_paths: frozenset[str] = frozenset()
    status_clock_min_y: int = 99999
    duplicate_check: bool = False
    off_canvas_check: bool = False
    sibling_overlap_check: bool = False


def make_node_class(profile: GeoProfile):
    """Create a Node class bound to the product profile's signature normalization rules."""

    class Node:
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
        def right(self) -> int:
            return self.x + self.w

        @property
        def bottom(self) -> int:
            return self.y + self.h

        def signature(self):
            if profile.status_clock_paths and self.path in profile.status_clock_paths and self.y >= profile.status_clock_min_y:
                return (
                    self.path, self.cls, self.y, self.h, self.hidden,
                    "<volatile>" if self.text else "<clock_group>",
                )
            if (profile.name == "zk1756" and self.cls == "obj" and len(self.kids) == 1
                    and _VOLATILE_TEXT.search(self.kids[0].text or "")):
                return (self.path, self.cls, self.x, self.y, self.h, self.hidden, "<clock_pill>")
            if _VOLATILE_TEXT.search(self.text or ""):
                return (self.path, self.cls, self.x, self.y, self.hidden, "<volatile>")
            if profile.pb_spin_paths and self.cls == "label" and self.w in profile.pb_spin_w:
                if self.path in profile.pb_spin_paths and _PB_SPIN_DIGITS.match(self.text or ""):
                    return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, "<clock_spin>")
            if (not profile.pb_spin_paths and profile.pb_spin_w and self.cls == "label"
                    and self.h == profile.pb_spin_h and self.w in profile.pb_spin_w
                    and _PB_SPIN_DIGITS.match(self.text or "")):
                return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, "<clock_spin>")
            return (self.path, self.cls, self.x, self.y, self.w, self.h, self.hidden, self.text)

        def label(self) -> str:
            text = (" " + repr(self.text[:20])) if self.text else ""
            return "%s(%s %dx%d@%d,%d%s)" % (self.path, self.cls, self.w, self.h, self.x, self.y, text)

    return Node


def _descendants(node):
    for kid in node.kids:
        yield kid
        yield from _descendants(kid)


def load(dump: dict[str, Any], node_cls=None, nested_path: bool = False):
    if node_cls is None:
        node_cls = make_node_class(GeoProfile("generic"))
    if not isinstance(dump, dict):
        return [], [], "geo dump is not an object"
    if "error" in dump:
        return [], [], "geo dump overflow: %s" % dump.get("error")
    roots = []
    flat = []
    for root in dump.get("roots", []):
        name = root.get("name", "root")
        node = node_cls({
            "p": name,
            "cls": "root",
            "x": root.get("x", 0), "y": root.get("y", 0),
            "w": root.get("w", 0), "h": root.get("h", 0),
            "kids": root.get("nodes", []),
        }, root_name=name)
        roots.append(node)

        def walk(n, prefix):
            n.path = ("%s/%s" % (prefix, n.path)) if prefix else n.path
            if n.cls != "root":
                flat.append(n)
            for k in n.kids:
                walk(k, n.path if nested_path else name)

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


def clipped_box(node, clipping_sizes: frozenset[tuple[int, int]]):
    rect = (node.x, node.y, node.right, node.bottom)
    clipped = False
    cur = node.parent
    while cur is not None and cur.cls != "root":
        if (cur.w, cur.h) in clipping_sizes:
            rect = _rect_intersect(rect, (cur.x, cur.y, cur.right, cur.bottom))
            clipped = True
            if rect is None:
                return None, True
        cur = cur.parent
    return rect, clipped


def invariants(dump: dict[str, Any], profile: GeoProfile, node_cls=None, nested_path: bool = False):
    roots, flat, err = load(dump, node_cls=node_cls, nested_path=nested_path)
    errors = []
    stats: dict[str, Any] = {}
    overflow = []
    off_canvas = []
    if err:
        errors.append(err)
        return {
            "ok": False, "errors": errors, "roots": roots, "nodes": flat,
            "stats": stats, "overflow": overflow, "off_canvas": off_canvas,
        }

    stats["nodes"] = len(flat)
    stats["roots"] = [(r.path, r.w, r.h) for r in roots] if profile.duplicate_check else len(roots)
    if not profile.duplicate_check:
        stats["used"] = dump.get("nodes_used", len(flat))

    if profile.duplicate_check:
        seen = set()
        for n in flat:
            if n.path in seen:
                errors.append("duplicate path %s" % n.path)
            seen.add(n.path)

    abs_bad = 0
    negative_size = 0
    zero_size = 0
    for root in roots:
        for n in _descendants(root):
            if n.w < 0 or n.h < 0:
                negative_size += 1
                errors.append(("negative size %s" if profile.duplicate_check else "negative size: %s") % n.label())
            elif n.w == 0 or n.h == 0:
                zero_size += 1
            parent = n.parent
            if parent is not None and parent.cls != "root":
                if n.x != parent.x + n.rx or n.y != parent.y + n.ry:
                    abs_bad += 1
                    errors.append("rel mismatch %s: parent=(%d,%d) + rel=(%d,%d) != (%d,%d)" % (
                        n.label(), parent.x, parent.y, n.rx, n.ry, n.x, n.y))
                if n.x < parent.x or n.y < parent.y or n.right > parent.right or n.bottom > parent.bottom:
                    overflow.append(n.label() + " > " + parent.label())
            elif parent is not None and profile.duplicate_check:
                if n.rx != n.x - parent.x or n.ry != n.y - parent.y:
                    abs_bad += 1
                    errors.append("abs/rel mismatch %s rx=%d exp=%d ry=%d exp=%d" % (
                        n.label(), n.rx, n.x - parent.x, n.ry, n.y - parent.y))
            if profile.off_canvas_check:
                if n.right <= root.x or n.bottom <= root.y or n.x >= root.right or n.y >= root.bottom:
                    off_canvas.append(n.label())

    if profile.duplicate_check:
        stats.update({
            "abs_mismatch": abs_bad,
            "negative_size": negative_size,
            "zero_size": zero_size,
            "off_canvas": len(off_canvas),
            "overflow": len(overflow),
        })
    return {
        "ok": len(errors) == 0,
        "errors": errors,
        "roots": roots,
        "nodes": flat,
        "stats": stats,
        "overflow": overflow[:20],
        "off_canvas": off_canvas[:20],
    }


def add_anchor(anchors: list[dict[str, Any]], name: str, node,
               exp_x=None, exp_y=None, exp_w=None, exp_h=None):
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


def run_audit(
    dump: dict[str, Any],
    profile: GeoProfile,
    canvas_w: int,
    canvas_h: int,
    fb_w: int | None = None,
    fb_h: int | None = None,
    detect_screen_fn: Callable | None = None,
    anchor_fn: Callable | None = None,
    overlap_skip_fn: Callable | None = None,
    nested_path: bool = False,
) -> dict[str, Any]:
    node_cls = make_node_class(profile)
    inv = invariants(dump, profile, node_cls=node_cls, nested_path=nested_path)
    roots = inv["roots"]
    flat = inv["nodes"]
    fb_w = int(fb_w or (roots[0].w if roots else canvas_w))
    fb_h = int(fb_h or (roots[0].h if roots else canvas_h))
    framed_mode = ((canvas_w, canvas_h) == profile.framed_canvas)
    content_h = (canvas_h - profile.framed_top_h) if framed_mode else canvas_h
    page_x = ((fb_w - canvas_w) // 2) if framed_mode else 0

    errors = list(inv["errors"])
    warnings: list[str] = []
    out_of_bounds: list[str] = []
    parent_overflow: list[str] = []
    sibling_overlaps: list[str] = []
    anchors: list[dict[str, Any]] = []

    screen_kind = detect_screen_fn(flat, canvas_w, content_h) if detect_screen_fn else "generic"

    for n in flat:
        if n.root_name == "sys" or n.hidden:
            continue
        if n.w == 0 or n.h == 0:
            if n.cls == "label" and (n.text or "").strip():
                warnings.append("zero-size visible label: %s" % n.label())
            continue
        rect, clipped = clipped_box(n, profile.clipping_sizes)
        if rect is None:
            continue
        x1, y1, x2, y2 = rect
        if framed_mode and n.root_name == "screen":
            bx1, by1, bx2, by2 = page_x, 0, page_x + canvas_w, content_h
        elif framed_mode:
            bx1, by1, bx2, by2 = 0, 0, fb_w, fb_h
        else:
            bx1, by1, bx2, by2 = 0, 0, canvas_w, canvas_h

        if x1 < bx1 or y1 < by1 or x2 > bx2 or y2 > by2:
            msg = "%s clipped_box=(%d,%d,%d,%d) exceeds (%d,%d,%d,%d)" % (
                n.label(), x1, y1, x2, y2, bx1, by1, bx2, by2)
            out_of_bounds.append(msg)
            errors.append("out_of_bounds: " + msg)

        p = n.parent
        if not clipped and p is not None and p.cls != "root" and p.w > 0 and p.h > 0:
            if n.x < p.x or n.y < p.y or n.right > p.right or n.bottom > p.bottom:
                ov = "%s overflows parent %s" % (n.label(), p.label())
                parent_overflow.append(ov)
                warnings.append("parent_overflow: " + ov)

    if profile.sibling_overlap_check:
        by_parent: dict[Any, list] = {}
        for n in flat:
            if n.root_name == "sys" or n.hidden or n.w <= 0 or n.h <= 0:
                continue
            if n.parent is not None:
                by_parent.setdefault(n.parent, []).append(n)
        for parent, kids in by_parent.items():
            if len(kids) < 2:
                continue
            for i in range(len(kids)):
                a = kids[i]
                ra, _ = clipped_box(a, profile.clipping_sizes)
                if ra is None:
                    continue
                for j in range(i + 1, len(kids)):
                    b = kids[j]
                    rb, _ = clipped_box(b, profile.clipping_sizes)
                    if rb is None:
                        continue
                    inter = _rect_intersect(ra, rb)
                    if inter is None:
                        continue
                    iw, ih = inter[2] - inter[0], inter[3] - inter[1]
                    if iw <= 0 or ih <= 0:
                        continue
                    if overlap_skip_fn and overlap_skip_fn(a, b, parent, page_x):
                        continue
                    msg = "%s <-> %s overlap (%dx%d@%d,%d)" % (
                        a.label(), b.label(), iw, ih, inter[0], inter[1])
                    sibling_overlaps.append(msg)
                    warnings.append("sibling_overlap: " + msg)

    if anchor_fn:
        anchor_fn(flat, anchors, errors, canvas_w, canvas_h, fb_w, fb_h, page_x, content_h, framed_mode, screen_kind)

    for a in anchors:
        if not a["ok"]:
            errors.append("anchor_mismatch %s: expected(%s) actual(%s)" % (a["name"], a["expected"], a["actual"]))

    return {
        "ok": len(errors) == 0,
        "screen_kind": screen_kind,
        "canvas": {
            "w": canvas_w, "h": canvas_h, "content_h": content_h,
            "fb_w": fb_w, "fb_h": fb_h, "page_x": page_x, "framed": framed_mode,
        },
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


def signature_map(dump, profile=None, nested_path: bool = False):
    node_cls = make_node_class(profile or GeoProfile("generic"))
    _roots, flat, _err = load(dump, node_cls=node_cls, nested_path=nested_path)
    return {n.path: n.signature() for n in flat}


def diff_against_baseline(dump, baseline, profile=None, nested_path: bool = False):
    current = signature_map(dump, profile=profile, nested_path=nested_path)
    base = {item[0]: tuple(item) for item in baseline}
    missing = sorted(set(base) - set(current))
    extra = sorted(set(current) - set(base))
    changed = []
    for path in sorted(set(base) & set(current)):
        if tuple(base[path]) != tuple(current[path]):
            changed.append((path, base[path], current[path]))
    return missing, extra, changed


def baseline_list(dump, profile=None, nested_path: bool = False):
    node_cls = make_node_class(profile or GeoProfile("generic"))
    _roots, flat, _err = load(dump, node_cls=node_cls, nested_path=nested_path)
    return [list(n.signature()) for n in sorted(flat, key=lambda n: n.path)]


def find(dump_nodes, predicate):
    return [n for n in dump_nodes if predicate(n)]


def by_text(nodes, text):
    return [n for n in nodes if text in (n.text or "")]


# ---------------------------------------------------------------------------
# Built-in Product Geometry Profiles (BS7535 / RG26C / ZK1756 / Generic)
# ---------------------------------------------------------------------------
def build_product_auditor(profile_name: str, extra_clipping: tuple[tuple[int, int], ...] = ()):
    name = (profile_name or "generic").lower()
    if name == "bs7535":
        profile = GeoProfile(
            name="bs7535",
            clipping_sizes=frozenset({
                (98, 345), (116, 390), (125, 348), (125, 390),
                (280, 224), (360, 768), (400, 860), (1280, 64),
            }) | frozenset(extra_clipping),
            framed_canvas=(-1, -1),
        )
        NodeCls = make_node_class(profile)

        def detect(flat, _cw, _ch):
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

        def anchors_fn(flat, anchors, errors, cw, ch, _fbw, _fbh, _px, _chh, _fr, sk):
            vis_screen = [n for n in flat if n.root_name == "screen" and not n.hidden]
            if sk in ("osd", "drawer"):
                add_anchor(anchors, "BS_TOP_BAR", next((n for n in vis_screen if n.w == 1280 and n.h == 64 and n.y == 0), None), 0, 0, 1280, 64)
                add_anchor(anchors, "BS_BOT_BAR", next((n for n in vis_screen if n.w == 1280 and n.h == 64 and n.y == 960), None), 0, 960, 1280, 64)
                calib_card = next((n for n in vis_screen if n.cls == "obj" and n.w == 680 and n.h == 660), None)
                if calib_card is not None:
                    add_anchor(anchors, "BS_AUX_CALIB", calib_card, 24, 104, 680, 660)
                    calib_save = next((n for n in vis_screen if n.cls == "obj" and n.w == 490 and n.h == 280), None)
                    if calib_save is not None:
                        add_anchor(anchors, "BS_AUX_CAL_SAVE", calib_save, 744, 280, 490, 280)
                if sk == "drawer":
                    drawer = next((n for n in vis_screen if n.w == 400 and n.h == 860), None)
                    add_anchor(anchors, "BS_DRAWER", drawer, 24, 82, 400, 860)
                    roll_box = next((n for n in vis_screen if n.w == 116 and n.h == 390), None)
                    if roll_box is not None:
                        errors.append("roll_box_visible_during_drawer: %s" % roll_box.label())
                    aux_card = next((n for n in vis_screen if n.cls == "obj" and n.y == 82 and n.x >= 400 and n.w >= 400), None)
                    if aux_card is not None:
                        add_anchor(anchors, "BS_AUX_CARD_X", aux_card, 448, 82, None, None)
            elif sk == "self_test":
                add_anchor(anchors, "BS_SELF_PANEL", next((n for n in vis_screen if n.w == 680 and n.h == 500 and n.cls == "obj"), None), (cw - 680) // 2, (ch - 500) // 2, 680, 500)
            elif sk == "playback":
                add_anchor(anchors, "BS_PB_PANEL", next((n for n in vis_screen if n.w == 1232 and n.h == 862), None), 24, 82, 1232, 862)
                add_anchor(anchors, "BS_PB_GRID", next((n for n in vis_screen if n.w == 1184 and n.h == 628), None), 49, 211, 1184, 628)
                if any(n.cls == "table" for n in vis_screen):
                    errors.append("playback_unexpected_table_widget: scheme 5A forbids table mode")
            elif sk == "video_play":
                add_anchor(anchors, "BS_FULL_TOP_BAR", next((n for n in vis_screen if n.w == 1280 and n.h == 56 and n.y == 0), None), 0, 0, 1280, 56)
                add_anchor(anchors, "BS_FULL_BOT_BAR", next((n for n in vis_screen if n.w == 1280 and n.h == 56 and n.y == 968), None), 0, 968, 1280, 56)
                if any(n.cls in ("bar", "slider") for n in vis_screen):
                    errors.append("video_play_unexpected_progress_bar: rule G4 forbids progress bars")

        return profile, NodeCls, detect, anchors_fn, None, False

    if name == "rg26c":
        profile = GeoProfile(
            name="rg26c",
            clipping_sizes=frozenset({(120, 392), (48, 400), (204, 153), (960, 48)}) | frozenset(extra_clipping),
            framed_canvas=(960, 720),
            framed_top_h=48,
            pb_spin_paths=frozenset({
                "screen/0/0/0/0/0/2/0/0/2/1", "screen/0/0/0/0/0/4/0/0/4/1",
                "screen/0/0/0/0/0/6/0/0/6/1", "screen/0/0/0/0/0/8/0/0/8/1",
                "screen/0/0/0/0/0/10/0/0/10/1",
            }),
            pb_spin_w=(60,),
            duplicate_check=True,
            off_canvas_check=True,
            sibling_overlap_check=True,
        )
        NodeCls = make_node_class(profile)

        def detect(flat, _cw, _ch):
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

        def overlap_skip(a, b, parent, page_x):
            if a.x == page_x + 10 and a.y == 131 and b.x == page_x + 10 and b.y == 131:
                return True
            if ((a.cls == "image" and a.w == parent.w and a.h == parent.h and b.cls == "label") or
                    (b.cls == "image" and b.w == parent.w and b.h == parent.h and a.cls == "label")):
                return True
            return False

        def anchors_fn(flat, anchors, errors, cw, _ch, fb_w, _fbh, page_x, content_h, framed_mode, sk):
            vis_screen = [n for n in flat if n.root_name == "screen" and not n.hidden]
            vis_top = [n for n in flat if n.root_name == "top" and not n.hidden]
            if framed_mode and fb_w == 1280:
                add_anchor(anchors, "RG_FRAME_LEFT_BAR", next((n for n in vis_top if n.x == 0 and n.y == 0 and n.w == 160 and n.h == 720), None), 0, 0, 160, 720)
                add_anchor(anchors, "RG_FRAME_RIGHT_BAR", next((n for n in vis_top if n.x == 1120 and n.y == 0 and n.w == 160 and n.h == 720), None), 1120, 0, 160, 720)
                add_anchor(anchors, "RG_FRAME_BOTTOM_BAR", next((n for n in vis_top if n.x == 160 and n.y == 672 and n.w == 960 and n.h == 48), None), 160, 672, 960, 48)
            if sk == "osd":
                add_anchor(anchors, "RG_TIME_BOX", next((n for n in vis_screen if n.w == 224 and n.h == 40), None), page_x + 10, 10, 224, 40)
                add_anchor(anchors, "RG_STATE_BOX", next((n for n in vis_screen if n.y == 10 and n.h == 40 and n.right == page_x + cw - 10), None), None, 10, None, 40)
                az = next((n for n in vis_screen if n.cls == "obj" and n.w == 104 and n.h == 32), None)
                if az is not None:
                    add_anchor(anchors, "RG_AZIMUTH_BOX", az, None, 60, 104, 32)
                roll = next((n for n in vis_screen if n.x == page_x + 10 and n.y == 182 and n.w == 120), None)
                if roll is not None:
                    add_anchor(anchors, "RG_ROLL_BOX", roll, page_x + 10, 182, 120, 392)
                    add_anchor(anchors, "RG_ROLL_LABEL", next((n for n in vis_screen if n.cls == "label" and n.x == page_x + 10 and n.y == 594 and n.w == 104), None), page_x + 10, 594, 104, 32)
                slots = next((n for n in vis_screen if n.w == 48 and n.h == 400), None)
                pitch = next((n for n in vis_screen if n.x == page_x + cw - 130 and n.y == 182 and n.w == 120), None)
                if slots is not None:
                    add_anchor(anchors, "RG_MENU_SLOTS_BOX", slots, None, None, 48, 400)
                    if pitch is not None:
                        errors.append("menu_open_conflict: pitch_box visible while top menu slots_box is open")
                elif pitch is not None:
                    add_anchor(anchors, "RG_PITCH_BOX", pitch, page_x + cw - 130, 182, 120, 392)
                    add_anchor(anchors, "RG_PITCH_LABEL", next((n for n in vis_screen if n.cls == "label" and n.right == page_x + cw - 10 and n.y == 594 and n.w == 104), None), page_x + cw - 114, 594, 104, 32)
                sub = next((n for n in vis_screen if n.y == 182 and n.right == page_x + cw - 80 and n.w >= 200), None)
                if sub is not None:
                    add_anchor(anchors, "RG_SUBMENU_BOX", sub, None, 182, None, None)
                rec = next((n for n in vis_top if n.w == 114 and n.h == 30), None)
                if rec is not None:
                    add_anchor(anchors, "RG_RECORD_BOX", rec, 170 if framed_mode else 10, 71, 114, 30)
            elif sk == "self_test":
                add_anchor(anchors, "RG_SELF_PANEL", next((n for n in vis_screen if n.w == 650 and n.cls == "obj"), None), page_x + (cw - 650) // 2, None, 650, None)
            elif sk == "playback":
                exp_fy = 16 if framed_mode else 28
                add_anchor(anchors, "RG_PB_BTN_MODE_PLAY", next((n for n in vis_screen if n.w == 176 and n.h == 36 and n.right == page_x + cw - 200), None), None, exp_fy + 7, 176, 36)
                add_anchor(anchors, "RG_PB_BTN_MODE_DEL", next((n for n in vis_screen if n.w == 176 and n.h == 36 and n.right == page_x + cw - 16), None), None, exp_fy + 7, 176, 36)
            elif sk == "video_play":
                add_anchor(anchors, "RG_PLAYBAR", next((n for n in vis_screen if n.w == 750 and n.h == 96), None), page_x + (cw - 750) // 2, content_h - 20 - 96, 750, 96)

        return profile, NodeCls, detect, anchors_fn, overlap_skip, True

    if name == "zk1756":
        profile = GeoProfile(
            name="zk1756",
            clipping_sizes=frozenset({(78, 276), (100, 278), (222, 44), (192, 144)}) | frozenset(extra_clipping),
            framed_canvas=(-1, -1),
            pb_spin_w=(55, 43),
            pb_spin_h=28,
            status_clock_paths=frozenset({"screen/0/1", "screen/0/1/0", "screen/0/1/0/0", "screen/0/1/1", "screen/0/1/1/0"}),
            status_clock_min_y=718,
        )
        NodeCls = make_node_class(profile)

        def detect(flat, _cw, _ch):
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

        def anchors_fn(flat, anchors, _errors, cw, ch, _fbw, _fbh, _px, _chh, _fr, sk):
            vis_screen = [n for n in flat if n.root_name == "screen" and not n.hidden]
            if sk == "osd":
                add_anchor(anchors, "ZK_STATUS_BAR", next((n for n in vis_screen if n.w == 1024 and n.h == 50 and n.y == 718), None), 0, 718, 1024, 50)
                yaw_box = next((n for n in vis_screen if n.w == 222 and n.h == 44 and n.y == 0), None)
                if yaw_box is not None:
                    add_anchor(anchors, "ZK_ATT_YAW", yaw_box, (cw - 222) // 2, 0, 222, 44)
                l1 = next((n for n in vis_screen if n.w == 180 and n.h == 428 and n.x == 20 and n.y == 77), None)
                if l1 is not None:
                    add_anchor(anchors, "ZK_MENU_L1", l1, 20, 77, 180, 428)
            elif sk == "self_test":
                add_anchor(anchors, "ZK_SELF_PANEL", next((n for n in vis_screen if n.w == 650 and n.cls == "obj"), None), (cw - 650) // 2, None, 650, None)
            elif sk == "playback":
                add_anchor(anchors, "ZK_PB_PREVIEW", next((n for n in vis_screen if n.w == 154 and n.h == 42), None), 688, 67, 154, 42)
                add_anchor(anchors, "ZK_PB_DELETE", next((n for n in vis_screen if n.w == 141 and n.h == 42), None), 877, 67, 141, 42)
            elif sk == "video_play":
                add_anchor(anchors, "ZK_PLAYBAR", next((n for n in vis_screen if n.w == 750 and n.h == 96), None), (cw - 750) // 2, ch - 20 - 96, 750, 96)

        return profile, NodeCls, detect, anchors_fn, None, False

    profile = GeoProfile(name=name or "generic", clipping_sizes=frozenset(extra_clipping), framed_canvas=(-1, -1))
    return profile, make_node_class(profile), None, None, None, False


class GeoAuditor:
    """Product-configured geometry auditor exposed by DeviceTwin / ProductAdapter."""

    def __init__(self, profile_name: str = "generic", extra_clipping=()):
        (
            self.profile,
            self.Node,
            self._detect_fn,
            self._anchors_fn,
            self._overlap_skip_fn,
            self._nested_path,
        ) = build_product_auditor(profile_name, tuple(tuple(x) for x in (extra_clipping or ())))

    def load(self, dump):
        return load(dump, node_cls=self.Node, nested_path=self._nested_path)

    def clipped_box(self, node):
        return clipped_box(node, self.profile.clipping_sizes)

    def invariants(self, dump):
        return invariants(dump, self.profile, node_cls=self.Node, nested_path=self._nested_path)

    def audit_geometry(self, dump, canvas_w=1024, canvas_h=768, fb_w=None, fb_h=None):
        return run_audit(
            dump,
            self.profile,
            canvas_w=canvas_w,
            canvas_h=canvas_h,
            fb_w=fb_w,
            fb_h=fb_h,
            detect_screen_fn=self._detect_fn,
            anchor_fn=self._anchors_fn,
            overlap_skip_fn=self._overlap_skip_fn,
            nested_path=self._nested_path,
        )

    def diff_against_baseline(self, dump, baseline):
        return diff_against_baseline(dump, baseline, profile=self.profile, nested_path=self._nested_path)

    def baseline_list(self, dump):
        return baseline_list(dump, profile=self.profile, nested_path=self._nested_path)
