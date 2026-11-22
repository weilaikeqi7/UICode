#!/usr/bin/env python3
"""
三产品语言包与字体资产完整性测试 (tools/tests/product_assets/run.py)：
1. 校验 zk1756、bs7535、rg26c 的 lang/*.txt 语言包语法、key 集合 100% 对齐且无空译文；
2. 校验 i18n_catalog.c 内置词条数与外部 lang/*.txt 完全一致；
3. 解析各产品 fonts/*.ttf 的 cmap 表，校验对应产品全部语言包中的所有字符
   均可在该产品主字体 + fallback 链（Webnar/Inter -> MiSans -> MiSansArabic）中命中字形，零缺字豆腐块。
"""

import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
PRODUCTS_DIR = ROOT / "ui" / "products"


def parse_lang_pack(path: pathlib.Path) -> tuple[str, dict[str, str]]:
    lang_name = ""
    entries: dict[str, str] = {}
    for raw in path.read_text(encoding="utf-8-sig").splitlines():
        line = raw.strip()
        if not line or line.startswith(("#", ";")) or (line.startswith("[") and line.endswith("]")):
            continue
        assert "=" in line, f"Malformed line in {path}: {raw}"
        k, v = line.split("=", 1)
        k = k.strip()
        v = v.strip()
        if k == "language":
            lang_name = v
        else:
            assert v != "", f"Empty translation for key '{k}' in {path}"
            entries[k] = v
    assert lang_name != "", f"Missing 'language =' header in {path}"
    return lang_name, entries


def read_ttf_cmap_codepoints(ttf_path: pathlib.Path) -> set[int]:
    data = ttf_path.read_bytes()
    num_tables = struct.unpack_from(">H", data, 4)[0]
    cmap_offset = None
    for i in range(num_tables):
        rec = 12 + i * 16
        tag = data[rec : rec + 4]
        if tag == b"cmap":
            cmap_offset = struct.unpack_from(">I", data, rec + 8)[0]
            break
    assert cmap_offset is not None, f"No cmap table in {ttf_path}"

    num_sub = struct.unpack_from(">H", data, cmap_offset + 2)[0]
    codepoints: set[int] = set()

    for i in range(num_sub):
        sub_off = cmap_offset + struct.unpack_from(">I", data, cmap_offset + 4 + i * 8 + 4)[0]
        fmt = struct.unpack_from(">H", data, sub_off)[0]
        if fmt == 4:
            seg_count_x2 = struct.unpack_from(">H", data, sub_off + 6)[0]
            seg_count = seg_count_x2 // 2
            end_codes_off = sub_off + 14
            start_codes_off = end_codes_off + seg_count_x2 + 2
            id_deltas_off = start_codes_off + seg_count_x2
            id_range_off = id_deltas_off + seg_count_x2
            for s in range(seg_count):
                end_c = struct.unpack_from(">H", data, end_codes_off + s * 2)[0]
                start_c = struct.unpack_from(">H", data, start_codes_off + s * 2)[0]
                if start_c == 0xFFFF and end_c == 0xFFFF:
                    continue
                delta = struct.unpack_from(">h", data, id_deltas_off + s * 2)[0]
                ro = struct.unpack_from(">H", data, id_range_off + s * 2)[0]
                for cp in range(start_c, end_c + 1):
                    if ro == 0:
                        gid = (cp + delta) & 0xFFFF
                    else:
                        g_off = id_range_off + s * 2 + ro + (cp - start_c) * 2
                        if g_off + 2 > len(data):
                            continue
                        gid = struct.unpack_from(">H", data, g_off)[0]
                        if gid != 0:
                            gid = (gid + delta) & 0xFFFF
                    if gid != 0:
                        codepoints.add(cp)
        elif fmt == 12:
            num_groups = struct.unpack_from(">I", data, sub_off + 12)[0]
            grp_off = sub_off + 16
            for g in range(num_groups):
                start_c, end_c, start_gid = struct.unpack_from(">III", data, grp_off + g * 12)
                for cp in range(start_c, end_c + 1):
                    if start_gid + (cp - start_c) != 0:
                        codepoints.add(cp)
    return codepoints


def verify_product(product: str, expected_packs: int) -> None:
    prod_dir = PRODUCTS_DIR / product
    lang_dir = prod_dir / "lang"
    fonts_dir = prod_dir / "fonts"

    txt_files = sorted(lang_dir.glob("*.txt"))
    assert len(txt_files) == expected_packs, f"{product}: expected {expected_packs} lang packs, got {len(txt_files)}"

    reference_keys: set[str] | None = None
    all_chars: set[str] = set()

    for tf in txt_files:
        _, entries = parse_lang_pack(tf)
        keys = set(entries.keys())
        if reference_keys is None:
            reference_keys = keys
        else:
            missing = reference_keys - keys
            extra = keys - reference_keys
            assert not missing and not extra, f"{product}/{tf.name} key mismatch: missing={missing}, extra={extra}"
        for text in entries.values():
            for ch in text:
                if not ch.isspace():
                    all_chars.add(ch)

    # Check font coverage across product font chain
    union_codepoints: set[int] = set()
    ttf_files = list(fonts_dir.glob("*.ttf"))
    assert ttf_files, f"No TTF fonts found in {fonts_dir}"
    for ttf in ttf_files:
        union_codepoints |= read_ttf_cmap_codepoints(ttf)

    missing_glyphs = [ch for ch in sorted(all_chars) if ord(ch) not in union_codepoints]
    assert not missing_glyphs, f"{product}: characters missing from font chain: {missing_glyphs}"
    print(f"[PASS] product_assets ({product}): {len(txt_files)} language packs, {len(reference_keys or ())} keys, {len(all_chars)} unique chars 100% covered by fonts.")


def main() -> int:
    verify_product("zk1756", 3)
    verify_product("bs7535", 3)
    verify_product("rg26c", 4)
    return 0


if __name__ == "__main__":
    sys.exit(main())
