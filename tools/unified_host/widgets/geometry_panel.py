"""Center column: live frame, geometry audit and the LVGL widget tree."""

from __future__ import annotations

import json
from typing import Any

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import (
    QFrame,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QPlainTextEdit,
    QSplitter,
    QTabWidget,
    QTreeWidget,
    QTreeWidgetItem,
    QVBoxLayout,
    QWidget,
)

from .canvas_tab import CanvasTab
from .canvas_view import flatten_geo


class GeometryPanel(QTabWidget):
    node_selected = Signal(dict)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setDocumentMode(True)
        self.setUsesScrollButtons(True)

        self.canvas_tab = CanvasTab(self)
        self.canvas = self.canvas_tab.canvas
        self.check_screen = self.canvas_tab.check_screen
        self.check_wireframe = self.canvas_tab.check_wireframe
        self.check_hidden = self.canvas_tab.check_hidden
        self.check_unclipped = self.canvas_tab.check_unclipped
        self.node_details = self.canvas_tab.node_details
        self.canvas.node_selected.connect(self._on_node_selected)
        self.addTab(self.canvas_tab, "实景")

        self.audit_tab = QWidget(self)
        audit_layout = QVBoxLayout(self.audit_tab)
        audit_layout.setContentsMargins(10, 10, 10, 10)
        audit_layout.setSpacing(6)
        self.audit_summary = QLabel("尚未抓取几何，连接模拟器后点击“抓几何&状态”。", self.audit_tab)
        self.audit_summary.setObjectName("Hint")
        audit_layout.addWidget(self.audit_summary)
        self.audit_view = QPlainTextEdit(self.audit_tab)
        self.audit_view.setReadOnly(True)
        audit_layout.addWidget(self.audit_view, 1)
        self.addTab(self.audit_tab, "体检")

        self.tree_tab = QWidget(self)
        tree_layout = QVBoxLayout(self.tree_tab)
        tree_layout.setContentsMargins(10, 10, 10, 10)
        tree_layout.setSpacing(6)
        filter_row = QHBoxLayout()
        filter_row.addWidget(QLabel("过滤", self.tree_tab))
        self.tree_filter = QLineEdit(self.tree_tab)
        self.tree_filter.setPlaceholderText("按路径或文本过滤控件树")
        filter_row.addWidget(self.tree_filter, 1)
        tree_layout.addLayout(filter_row)
        splitter = QSplitter(Qt.Vertical, self.tree_tab)
        self.tree = QTreeWidget(splitter)
        self.tree.setHeaderLabels(["节点路径", "cls", "x", "y", "w", "h", "rx", "ry", "vis", "text"])
        self.tree.setAlternatingRowColors(True)
        self.tree.setUniformRowHeights(True)
        self.tree.setColumnWidth(0, 300)
        self.tree.itemSelectionChanged.connect(self._on_tree_selected)
        splitter.addWidget(self.tree)
        self.state_view = QPlainTextEdit(splitter)
        self.state_view.setReadOnly(True)
        splitter.addWidget(self.state_view)
        splitter.setStretchFactor(0, 2)
        splitter.setStretchFactor(1, 1)
        tree_layout.addWidget(splitter, 1)
        self.addTab(self.tree_tab, "控件树")

        self._dump = {}
        self._flat_nodes = []
        self._audit = {}
        self.tree_filter.textChanged.connect(self._populate_tree)
        self.check_screen.toggled.connect(self._apply_canvas_options)
        self.check_wireframe.toggled.connect(self._apply_canvas_options)
        self.check_hidden.toggled.connect(self._apply_canvas_options)
        self.check_unclipped.toggled.connect(self._apply_canvas_options)

    # ------------------------------------------------------------------ helpers
    def _apply_canvas_options(self):
        self.canvas.set_options(self.check_screen.isChecked(), self.check_wireframe.isChecked(),
                                self.check_hidden.isChecked(), self.check_unclipped.isChecked())

    def set_inspection(self, inspection: dict[str, Any]):
        dump = inspection.get("geo") or {}
        audit = inspection.get("audit") or {}
        self._dump = dump
        self._audit = audit
        self.canvas.set_geo(dump, audit)
        self._apply_canvas_options()
        self.audit_view.setPlainText(json.dumps(audit, ensure_ascii=False, indent=2, default=str))
        self.state_view.setPlainText(json.dumps(inspection.get("state") or {}, ensure_ascii=False,
                                                indent=2, default=str))
        self.audit_summary.setText(self._audit_summary(audit))
        self._populate_tree()

    @staticmethod
    def _audit_summary(audit: dict[str, Any]) -> str:
        if not audit:
            return "尚未抓取几何，连接模拟器后点击“抓几何&状态”。"
        canvas = audit.get("canvas") or {}
        stats = audit.get("stats") or {}
        return "%s　画布 %sx%s　节点 %s　越界 %s　错误 %s" % (
            "PASS" if audit.get("ok") else "FAIL",
            canvas.get("fb_w", "?"), canvas.get("fb_h", "?"),
            stats.get("nodes", len(audit.get("nodes") or [])),
            len(audit.get("out_of_bounds") or []), len(audit.get("errors") or []),
        )

    def _populate_tree(self):
        self.tree.setUpdatesEnabled(False)
        try:
            self.tree.clear()
            needle = self.tree_filter.text().strip().lower()
            # The legacy tree always lists hidden nodes; the checkbox only
            # controls whether they are drawn/clickable on the canvas.
            self._flat_nodes = flatten_geo(self._dump, include_hidden=True)
            by_node = {id(item["node"]): item for item in self._flat_nodes}

            def add(node, parent_item, depth):
                if needle and needle not in (node["path"] + " " + node["text"]).lower():
                    return
                item = QTreeWidgetItem([
                    node["path"], node["cls"], str(node["x"]), str(node["y"]),
                    str(node["w"]), str(node["h"]),
                    str(node["node"].get("rx", node["x"])), str(node["node"].get("ry", node["y"])),
                    "0" if node["hidden"] else "1", node["text"],
                ])
                item.setData(0, Qt.UserRole, node["path"])
                if parent_item is None:
                    self.tree.addTopLevelItem(item)
                else:
                    parent_item.addChild(item)
                if depth < 40:
                    for child in node["node"].get("kids", []) or []:
                        child_flat = by_node.get(id(child))
                        if child_flat:
                            add(child_flat, item, depth + 1)

            for root in self._dump.get("roots", []):
                for node in root.get("nodes", []):
                    flat = by_node.get(id(node))
                    if flat:
                        add(flat, None, 0)
        finally:
            self.tree.setUpdatesEnabled(True)

    def _on_tree_selected(self):
        item = self.tree.currentItem()
        if item is None:
            return
        path = item.data(0, Qt.UserRole) or ""
        node = next((candidate for candidate in self._flat_nodes if candidate["path"] == path), None)
        if node:
            self.canvas.select_path(path)
            self._show_node(node)
            self.node_selected.emit(node)

    def _on_node_selected(self, node):
        self._show_node(node)
        for index in range(self.tree.topLevelItemCount()):
            if self._select_tree_path(self.tree.topLevelItem(index), node["path"]):
                break

    def _select_tree_path(self, item, path):
        if item.data(0, Qt.UserRole) == path:
            self.tree.setCurrentItem(item)
            return True
        for index in range(item.childCount()):
            if self._select_tree_path(item.child(index), path):
                return True
        return False

    def _show_node(self, node):
        self.node_details.setText(
            "%s　·　%s　·　x=%s y=%s w=%s h=%s　·　%s%s" % (
                node["path"], node["cls"], int(node["x"]), int(node["y"]),
                int(node["w"]), int(node["h"]),
                "隐藏" if node["hidden"] else "显示",
                ("　·　" + node["text"]) if node["text"] else "",
            )
        )

    def set_view_values(self, values: dict[str, Any]):
        pairs = (
            (self.check_screen, "show_screen", True),
            (self.check_wireframe, "show_wireframe", False),
            (self.check_hidden, "show_hidden", False),
            (self.check_unclipped, "show_unclipped", False),
        )
        for check, key, default in pairs:
            if key not in values:
                continue
            check.blockSignals(True)
            check.setChecked(bool(values.get(key, default)))
            check.blockSignals(False)
        self._apply_canvas_options()
