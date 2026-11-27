from __future__ import annotations

import json
from typing import Any

from PySide6.QtCore import Qt
from PySide6.QtWidgets import (
    QCheckBox,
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

from .canvas_view import CanvasView, flatten_geo


class GeometryPanel(QTabWidget):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.canvas_tab = QWidget()
        canvas_layout = QVBoxLayout(self.canvas_tab)
        options = QHBoxLayout()
        self.check_screen = QCheckBox("显示模拟器实景")
        self.check_wireframe = QCheckBox("叠加控件线框")
        self.check_hidden = QCheckBox("显示隐藏控件")
        self.check_unclipped = QCheckBox("显示未裁剪原始框")
        self.check_screen.setChecked(True)
        for check in (self.check_screen, self.check_wireframe, self.check_hidden, self.check_unclipped):
            options.addWidget(check)
        options.addStretch(1)
        canvas_layout.addLayout(options)
        self.canvas = CanvasView()
        canvas_layout.addWidget(self.canvas, 1)
        self.node_details = QLineEdit()
        self.node_details.setReadOnly(True)
        self.node_details.setPlaceholderText("点击画布或控件树查看坐标、尺寸、文本和隐藏状态")
        canvas_layout.addWidget(self.node_details)
        self.canvas.node_selected.connect(self._on_node_selected)
        self.addTab(self.canvas_tab, "模拟器实景 & 空间透视")

        self.audit_view = QPlainTextEdit()
        self.audit_view.setReadOnly(True)
        self.addTab(self.audit_view, "位置与大小合理性体检")

        self.tree_tab = QWidget()
        tree_layout = QVBoxLayout(self.tree_tab)
        filter_row = QHBoxLayout()
        filter_row.addWidget(QLabel("过滤(路径/文本)"))
        self.tree_filter = QLineEdit()
        filter_row.addWidget(self.tree_filter, 1)
        tree_layout.addLayout(filter_row)
        splitter = QSplitter(Qt.Vertical)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["节点路径", "cls", "x", "y", "w", "h", "rx", "ry", "vis", "text"])
        self.tree.itemSelectionChanged.connect(self._on_tree_selected)
        splitter.addWidget(self.tree)
        self.state_view = QPlainTextEdit()
        self.state_view.setReadOnly(True)
        splitter.addWidget(self.state_view)
        tree_layout.addWidget(splitter, 1)
        self.addTab(self.tree_tab, "LVGL 控件树 & STATE_DUMP")
        self._dump = {}
        self._flat_nodes = []
        self.tree_filter.textChanged.connect(self._populate_tree)
        self.check_screen.toggled.connect(self._apply_canvas_options)
        self.check_wireframe.toggled.connect(self._apply_canvas_options)
        self.check_hidden.toggled.connect(self._apply_canvas_options)
        self.check_unclipped.toggled.connect(self._apply_canvas_options)

    def _apply_canvas_options(self):
        self.canvas.set_options(self.check_screen.isChecked(), self.check_wireframe.isChecked(),
                                self.check_hidden.isChecked(), self.check_unclipped.isChecked())

    def set_inspection(self, inspection: dict[str, Any]):
        dump = inspection.get("geo") or {}
        audit = inspection.get("audit") or {}
        self._dump = dump
        self.canvas.set_geo(dump, audit)
        self._apply_canvas_options()
        self.audit_view.setPlainText(json.dumps(audit, ensure_ascii=False, indent=2, default=str))
        self.state_view.setPlainText(json.dumps(inspection.get("state") or {}, ensure_ascii=False,
                                                indent=2, default=str))
        self._populate_tree()

    def _populate_tree(self):
        self.tree.clear()
        needle = self.tree_filter.text().strip().lower()
        # The legacy tree always lists hidden nodes; the checkbox only controls
        # whether they are drawn/clickable on the canvas.
        self._flat_nodes = flatten_geo(self._dump, include_hidden=True)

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
                    child_flat = next((candidate for candidate in self._flat_nodes
                                       if candidate["node"] is child), None)
                    if child_flat:
                        add(child_flat, item, depth + 1)

        for root in self._dump.get("roots", []):
            for node in root.get("nodes", []):
                flat = next((candidate for candidate in self._flat_nodes if candidate["node"] is node), None)
                if flat:
                    add(flat, None, 0)
        self.tree.expandAll()

    def _on_tree_selected(self):
        item = self.tree.currentItem()
        if item is None:
            return
        path = item.data(0, Qt.UserRole) or ""
        node = next((candidate for candidate in self._flat_nodes if candidate["path"] == path), None)
        if node:
            self.canvas.select_path(path)
            self._show_node(node)

    def _on_node_selected(self, node):
        self._show_node(node)
        for index in range(self.tree.topLevelItemCount()):
            self._select_tree_path(self.tree.topLevelItem(index), node["path"])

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
            "path=%s | cls=%s | x=%s y=%s w=%s h=%s | vis=%s | text=%s" % (
                node["path"], node["cls"], node["x"], node["y"], node["w"], node["h"],
                not node["hidden"], node["text"],
            )
        )

    def set_view_values(self, values: dict[str, Any]):
        self.check_screen.setChecked(bool(values.get("show_screen", True)))
        self.check_wireframe.setChecked(bool(values.get("show_wireframe", False)))
        self.check_hidden.setChecked(bool(values.get("show_hidden", False)))
        self.check_unclipped.setChecked(bool(values.get("show_unclipped", False)))
        if "tree_filter" in values:
            self.tree_filter.setText(str(values.get("tree_filter") or ""))
