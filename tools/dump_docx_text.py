"""把协议文档全文（段落 + 表格）导出为纯文本，便于按章节定位数据定义。

用法：
    python dump_docx_text.py <docx> <out.txt>
"""

import sys
from docx import Document
from docx.table import Table
from docx.text.paragraph import Paragraph


def iter_block_items(parent):
    """按文档顺序交替产出段落和表格。"""
    body = parent.element.body
    for child in body.iterchildren():
        if child.tag.endswith("}p"):
            yield Paragraph(child, parent)
        elif child.tag.endswith("}tbl"):
            yield Table(child, parent)


def main():
    src, dst = sys.argv[1], sys.argv[2]
    doc = Document(src)

    lines = []
    for block in iter_block_items(doc):
        if isinstance(block, Paragraph):
            text = block.text.strip()
            if not text:
                continue
            style = block.style.name if block.style is not None else ""
            prefix = f"[{style}] " if style and style.lower() != "normal" else ""
            lines.append(prefix + text)
        else:
            lines.append("<<TABLE>>")
            for row in block.rows:
                cells = [c.text.strip().replace("\n", " ") for c in row.cells]
                lines.append("  | " + " | ".join(cells) + " |")
            lines.append("<<END TABLE>>")

    with open(dst, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))

    print(f"段落/表格块: {len(lines)} 行 -> {dst}")


if __name__ == "__main__":
    main()
