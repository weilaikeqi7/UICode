"""Center canvas with real frame display, LVGL geometry wireframe, and visual baseline diff."""

from __future__ import annotations

from typing import Any

from PySide6.QtCore import QRectF, Qt, Signal
from PySide6.QtGui import QColor, QFont, QImage, QPainter, QPen
from PySide6.QtWidgets import QWidget

from ..protocol import BinaryFrame


def flatten_geo(dump: dict[str, Any], include_hidden: bool = False):
    result = []

    def walk(node, root_name, depth):
        if not isinstance(node, dict):
            return
        hidden = bool(node.get("hidden"))
        if hidden and not include_hidden:
            return
        x = float(node.get("x", node.get("rx", 0)))
        y = float(node.get("y", node.get("ry", 0)))
        w = float(node.get("w", 0))
        h = float(node.get("h", 0))
        local_path = str(node.get("p", ""))
        path = "%s/%s" % (root_name, local_path) if root_name and local_path else local_path
        item = {
            "root": root_name, "path": path, "cls": node.get("cls", ""),
            "x": x, "y": y, "w": w, "h": h,
            "right": x + w, "bottom": y + h,
            "rx": float(node.get("rx", 0)), "ry": float(node.get("ry", 0)),
            "depth": depth, "hidden": hidden, "text": node.get("text", ""),
            "rect": [x, y, x + w, y + h], "clipped": False, "node": node,
        }
        result.append(item)
        for child in node.get("kids", []) or []:
            walk(child, root_name, depth + 1)

    for root in dump.get("roots", []):
        root_name = str(root.get("name", "screen"))
        for node in root.get("nodes", []):
            walk(node, root_name, 0)
    return result


def flatten_audit(audit: dict[str, Any]):
    result = []
    for raw in audit.get("nodes", []) or []:
        if not isinstance(raw, dict):
            continue
        item = dict(raw)
        item["x"] = float(item.get("x", 0))
        item["y"] = float(item.get("y", 0))
        item["w"] = float(item.get("w", 0))
        item["h"] = float(item.get("h", 0))
        item["depth"] = int(item.get("depth", 0))
        item["hidden"] = bool(item.get("hidden", False))
        item["root"] = str(item.get("root", ""))
        item["path"] = str(item.get("path", ""))
        item["cls"] = str(item.get("cls", ""))
        item["text"] = str(item.get("text", "") or "")
        rect = item.get("rect")
        item["rect"] = ([float(value) for value in rect]
                        if isinstance(rect, (list, tuple)) and len(rect) == 4 else None)
        result.append(item)
    return result


def node_rect(item: dict[str, Any], show_unclipped: bool = False):
    if not show_unclipped:
        rect = item.get("rect")
        if isinstance(rect, (list, tuple)) and len(rect) == 4:
            return tuple(float(value) for value in rect)
    x = float(item.get("x", 0))
    y = float(item.get("y", 0))
    return x, y, x + float(item.get("w", 0)), y + float(item.get("h", 0))


def compute_visual_diff(cur: QImage, base: QImage) -> tuple[QImage | None, float]:
    """Return a translucent magenta overlay highlighting changed pixels + mismatch %."""
    if cur.isNull() or base.isNull():
        return None, 0.0
    if cur.size() != base.size():
        base = base.scaled(cur.size())
    a = cur.convertToFormat(QImage.Format_RGB32)
    b = base.convertToFormat(QImage.Format_RGB32)
    w, h = a.width(), a.height()
    overlay = QImage(w, h, QImage.Format_ARGB32)
    overlay.fill(0)
    step = 2 if w * h > 300000 else 1
    changed = 0
    sampled = 0
    for y in range(0, h, step):
        for x in range(0, w, step):
            pa = a.pixel(x, y)
            pb = b.pixel(x, y)
            sampled += 1
            dr = abs(((pa >> 16) & 0xFF) - ((pb >> 16) & 0xFF))
            dg = abs(((pa >> 8) & 0xFF) - ((pb >> 8) & 0xFF))
            db = abs((pa & 0xFF) - (pb & 0xFF))
            if dr + dg + db > 24:
                changed += 1
                overlay.setPixel(x, y, 0xA8FF2D75)
                if step == 2 and x + 1 < w and y + 1 < h:
                    overlay.setPixel(x + 1, y, 0xA8FF2D75)
                    overlay.setPixel(x, y + 1, 0xA8FF2D75)
                    overlay.setPixel(x + 1, y + 1, 0xA8FF2D75)
    pct = (changed * 100.0 / max(1, sampled))
    return overlay, pct


class CanvasView(QWidget):
    node_selected = Signal(dict)
    diff_updated = Signal(float)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumSize(420, 320)
        self._image = QImage()
        self._baseline_image = QImage()
        self._diff_overlay: QImage | None = None
        self._diff_pct: float = 0.0
        self._frame_width = 0
        self._frame_height = 0
        self._geo = {}
        self._audit = {}
        self._cinfo = {}
        self._canvas_nodes = []
        self._selected_path = ""
        self.show_screen = True
        self.show_wireframe = False
        self.show_hidden = False
        self.show_unclipped = False
        self.show_diff = False
        self._view_rect = QRectF()
        self._scale = 1.0
        self._offset_x = 0.0
        self._offset_y = 0.0

    def capture_baseline(self) -> bool:
        if self._image.isNull():
            return False
        self._baseline_image = self._image.copy()
        self._recompute_diff()
        self.update()
        return True

    def _recompute_diff(self):
        if self.show_diff and not self._image.isNull() and not self._baseline_image.isNull():
            self._diff_overlay, self._diff_pct = compute_visual_diff(self._image, self._baseline_image)
        else:
            self._diff_overlay = None
            self._diff_pct = 0.0
        self.diff_updated.emit(self._diff_pct)

    def set_frame(self, frame: BinaryFrame):
        image = QImage()
        if not image.loadFromData(frame.ppm, "PPM"):
            return
        self._image = image
        self._frame_width = frame.width
        self._frame_height = frame.height
        self._recompute_diff()
        self.update()

    def clear_frame(self):
        self._image = QImage()
        self._diff_overlay = None
        self._diff_pct = 0.0
        self._frame_width = self._frame_height = 0
        self.update()

    def set_geo(self, dump: dict[str, Any], audit: dict[str, Any] | None = None):
        self._geo = dump or {}
        self._audit = audit or {}
        audit_nodes = flatten_audit(self._audit)
        self._canvas_nodes = audit_nodes or flatten_geo(self._geo, include_hidden=self.show_hidden)
        self.update()

    def set_options(self, show_screen=None, show_wireframe=None, show_hidden=None,
                    show_unclipped=None, show_diff=None):
        if show_screen is not None:
            self.show_screen = bool(show_screen)
        if show_wireframe is not None:
            self.show_wireframe = bool(show_wireframe)
        if show_hidden is not None:
            self.show_hidden = bool(show_hidden)
        if show_unclipped is not None:
            self.show_unclipped = bool(show_unclipped)
        if show_diff is not None:
            self.show_diff = bool(show_diff)
            self._recompute_diff()
        if not flatten_audit(self._audit):
            self._canvas_nodes = flatten_geo(self._geo, include_hidden=self.show_hidden)
        self.update()

    def select_path(self, path: str):
        self._selected_path = path or ""
        self.update()

    def selected_node(self):
        return next((item for item in self._canvas_nodes if item["path"] == self._selected_path), None)

    def _update_transform(self):
        self._cinfo = dict(self._audit.get("canvas") or {})
        fb_w = int(self._cinfo.get("fb_w", 0) or 0)
        fb_h = int(self._cinfo.get("fb_h", 0) or 0)
        if fb_w <= 0 or fb_h <= 0:
            roots = self._geo.get("roots") or []
            screen = next((root for root in roots if root.get("name") == "screen"),
                          roots[0] if roots else {})
            fb_w = int(screen.get("w", self._frame_width or 1))
            fb_h = int(screen.get("h", self._frame_height or 1))
        if fb_w <= 0 or fb_h <= 0:
            fb_w, fb_h = 640, 480
        self._frame_width = fb_w
        self._frame_height = fb_h
        margin = 12.0
        avail_w = max(10.0, self.width() - margin * 2)
        avail_h = max(10.0, self.height() - margin * 2)
        self._scale = min(avail_w / self._frame_width, avail_h / self._frame_height)
        draw_w = self._frame_width * self._scale
        draw_h = self._frame_height * self._scale
        self._offset_x = (self.width() - draw_w) / 2.0
        self._offset_y = (self.height() - draw_h) / 2.0
        self._view_rect = QRectF(self._offset_x, self._offset_y, draw_w, draw_h)

    def _screen_rect(self, x, y, w, h):
        return QRectF(self._offset_x + x * self._scale,
                      self._offset_y + y * self._scale,
                      w * self._scale, h * self._scale)

    def _draw_content_reference(self, painter, show_wireframe):
        if not self._cinfo or not show_wireframe:
            return
        page_x = float(self._cinfo.get("page_x", 0) or 0)
        content_w = float(self._cinfo.get("w", self._frame_width) or self._frame_width)
        content_h = float(self._cinfo.get("content_h", self._frame_height) or self._frame_height)
        framed = bool(self._cinfo.get("framed", False))
        if not framed and page_x == 0 and content_w == self._frame_width and content_h == self._frame_height:
            return
        rect = self._screen_rect(page_x, 0, content_w, content_h)
        painter.setPen(QPen(QColor(45, 140, 255), 1.0, Qt.DashLine))
        painter.drawRect(rect)
        if framed:
            painter.setPen(QColor(136, 153, 170))
            painter.setFont(QFont("Arial", 8))
            painter.drawText(rect.adjusted(4, 4, -4, -4), Qt.AlignLeft | Qt.AlignTop, "左边条 160 / 右边条 160")
            painter.drawText(rect.adjusted(4, 4, -4, -4), Qt.AlignRight | Qt.AlignBottom, "底条 %dx48" % int(content_w))

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.fillRect(self.rect(), QColor(14, 18, 22))
        self._update_transform()
        show_image = self.show_screen and not self._image.isNull()
        if show_image:
            painter.setRenderHint(QPainter.SmoothPixmapTransform, True)
            painter.drawImage(self._view_rect, self._image)
            if self.show_diff and self._diff_overlay is not None:
                painter.drawImage(self._view_rect, self._diff_overlay)
        else:
            painter.fillRect(self._view_rect, QColor(18, 24, 32))
            painter.setPen(QColor(94, 107, 121))
            painter.setFont(QFont("MiSans", 9))
            painter.drawText(self._view_rect, Qt.AlignCenter,
                             "无实景帧　·　左侧点击“启动并连接 UI”或切换为实机板端联调")
        painter.setPen(QPen(QColor(51, 64, 77), 1.0))
        painter.drawRect(self._view_rect)
        show_wireframe = self.show_wireframe or not show_image
        self._draw_content_reference(painter, show_wireframe)

        oob_messages = [str(message) for message in self._audit.get("out_of_bounds", []) or []]
        if show_wireframe or self._selected_path or oob_messages:
            for item in sorted(self._canvas_nodes, key=lambda value: value.get("depth", 0)):
                if item["root"] == "sys" or (item["hidden"] and not self.show_hidden):
                    continue
                if item["w"] <= 0 or item["h"] <= 0:
                    continue
                x1, y1, x2, y2 = node_rect(item, self.show_unclipped)
                if x2 <= x1 or y2 <= y1:
                    continue
                selected = item["path"] == self._selected_path
                out_of_bounds = bool(item["path"] and any(item["path"] in message for message in oob_messages))
                if not show_wireframe and not selected and not out_of_bounds:
                    continue
                if selected:
                    color, width = QColor(0, 255, 255), 3.0
                elif out_of_bounds:
                    color, width = QColor(255, 59, 48), 2.0
                elif item["root"] == "top":
                    color, width = QColor(178, 102, 255), 1.0
                elif item["cls"] == "label":
                    color, width = QColor(48, 209, 88), 1.0
                elif item["cls"] == "image":
                    color, width = QColor(255, 159, 10), 1.0
                else:
                    color, width = QColor(77, 163, 255), 1.0
                rect = self._screen_rect(x1, y1, x2 - x1, y2 - y1)
                pen = QPen(color, width, Qt.DashLine if item["hidden"] else Qt.SolidLine)
                if item["hidden"]:
                    pen.setDashPattern([2, 2])
                painter.setPen(pen)
                painter.drawRect(rect)
                if (show_wireframe and item["cls"] == "label" and item["text"].strip()
                        and (x2 - x1) * self._scale >= 24):
                    painter.setFont(QFont("Arial", 7))
                    painter.setPen(QColor(216, 245, 223))
                    painter.drawText(rect.adjusted(3, 2, -2, -2), Qt.AlignLeft | Qt.AlignTop, item["text"][:16])
        painter.setPen(QColor(120, 130, 140))
        painter.drawText(self.rect().adjusted(8, 8, -8, -8),
                         Qt.AlignBottom | Qt.AlignRight,
                         "%dx%d %.2fx%s" % (self._frame_width, self._frame_height, self._scale,
                                            (" | Δ%.2f%%" % self._diff_pct) if self.show_diff else ""))

    def mousePressEvent(self, event):
        if event.button() != Qt.LeftButton:
            return
        self._update_transform()
        x = (event.position().x() - self._offset_x) / max(self._scale, 0.001)
        y = (event.position().y() - self._offset_y) / max(self._scale, 0.001)
        margin = 2.0 / max(self._scale, 0.001)
        hits = []
        for item in self._canvas_nodes:
            if item["root"] == "sys" or (item["hidden"] and not self.show_hidden):
                continue
            if item["w"] <= 0 or item["h"] <= 0:
                continue
            x1, y1, x2, y2 = node_rect(item, self.show_unclipped)
            if x1 - margin <= x <= x2 + margin and y1 - margin <= y <= y2 + margin:
                hits.append(item)
        if hits:
            hits.sort(key=lambda item: ((node_rect(item, self.show_unclipped)[2] -
                                         node_rect(item, self.show_unclipped)[0]) *
                                        (node_rect(item, self.show_unclipped)[3] -
                                         node_rect(item, self.show_unclipped)[1]),
                                        -item.get("depth", 0)))
            self._selected_path = hits[0]["path"]
            self.node_selected.emit(hits[0])
            self.update()
