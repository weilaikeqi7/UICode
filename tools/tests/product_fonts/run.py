import argparse
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[3]
TEST_DIR = Path(__file__).resolve().parent


def codepoints(path):
    data = path.read_bytes()
    table_count = struct.unpack_from(">H", data, 4)[0]
    tables = {}
    for index in range(table_count):
        tag, checksum, offset, length = struct.unpack_from(">4sIII", data, 12 + index * 16)
        tables[tag] = offset
    cmap = tables[b"cmap"]
    subtable_count = struct.unpack_from(">H", data, cmap + 2)[0]
    result = set()
    for index in range(subtable_count):
        platform, encoding, relative = struct.unpack_from(">HHI", data, cmap + 4 + index * 8)
        if platform != 0 and not (platform == 3 and encoding in (1, 10)):
            continue
        start = cmap + relative
        kind = struct.unpack_from(">H", data, start)[0]
        if kind == 12:
            group_count = struct.unpack_from(">I", data, start + 12)[0]
            for group in range(group_count):
                first, last, glyph = struct.unpack_from(">III", data, start + 16 + group * 12)
                result.update(range(first + (glyph == 0), last + 1))
        elif kind == 4:
            segment_count = struct.unpack_from(">H", data, start + 6)[0] // 2
            end_base = start + 14
            start_base = end_base + segment_count * 2 + 2
            delta_base = start_base + segment_count * 2
            range_base = delta_base + segment_count * 2
            for segment in range(segment_count):
                first = struct.unpack_from(">H", data, start_base + segment * 2)[0]
                last = struct.unpack_from(">H", data, end_base + segment * 2)[0]
                delta = struct.unpack_from(">h", data, delta_base + segment * 2)[0]
                relative = struct.unpack_from(">H", data, range_base + segment * 2)[0]
                for point in range(first, min(last + 1, 65535)):
                    if relative:
                        address = range_base + segment * 2 + relative + (point - first) * 2
                        glyph = struct.unpack_from(">H", data, address)[0]
                        if glyph:
                            glyph = (glyph + delta) & 65535
                    else:
                        glyph = (point + delta) & 65535
                    if glyph:
                        result.add(point)
    return result


def pack_points(path):
    values = []
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        if "=" in line and not line.lstrip().startswith(("#", ";", "//")):
            values.append(line.split("=", 1)[1].strip())
    return {ord(letter) for letter in "".join(values) if not letter.isspace()}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--baseline-ref")
    parser.add_argument("--skip-assets", action="store_true")
    parser.add_argument("--lvgl-build", type=Path)
    args = parser.parse_args()
    reference = ROOT / "ui/product/rg26c/fonts/MiSans-Regular.ttf"
    reference_hash = hashlib.sha256(reference.read_bytes()).hexdigest()
    fallback_points = codepoints(reference)
    for product in ("bs7535", "zk1756"):
        base = ROOT / "ui/product" / product
        if not args.skip_assets:
            copied = base / "fonts/MiSans-Regular.ttf"
            assert hashlib.sha256(copied.read_bytes()).hexdigest() == reference_hash
        primary_sets = [codepoints(font) for font in sorted((base / "fonts").glob("Webnar-*.ttf"))]
        for pack in sorted((base / "lang").glob("*.txt")):
            needed = pack_points(pack)
            missing = needed - (set.intersection(*primary_sets) | fallback_points)
            print(f"{product} {pack.name}: {len(needed)} codepoints, {len(missing)} missing: "
                  + " ".join(f"U+{point:04X}" for point in sorted(missing)), flush=True)
            if pack.name.startswith("0"):
                assert not missing
        source_path = f"ui/product/{product}/platform/font.c"
        if args.baseline_ref:
            source = subprocess.check_output(
                ["git", "show", f"{args.baseline_ref}:{source_path}"], cwd=ROOT
            ).decode("utf-8-sig")
        else:
            source = (ROOT / source_path).read_text(encoding="utf-8-sig")
        source = re.sub(r"^#include[^\n]*\n", "", source, flags=re.MULTILINE)
        with tempfile.TemporaryDirectory(prefix=f"{product}_fonts_") as directory:
            scratch = Path(directory)
            (scratch / "product_font_source.h").write_text(source, encoding="utf-8")
            executable = scratch / "product_fonts.exe"
            command = [args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(scratch),
                       f"-DPRODUCT_{product.upper()}", str(TEST_DIR / "test.c"), "-o", str(executable)]
            if args.lvgl_build:
                build = args.lvgl_build.resolve()
                command += ["-DPRODUCT_FONT_REAL_BACKEND", "-DLV_CONF_INCLUDE_SIMPLE", "-I", str(ROOT),
                            "-I", str(ROOT / "freetype/include"), str(build / "lvgl/liblvgl.a"),
                            "D:/msys64/ucrt64/lib/libSDL2.dll.a", str(build / "freetype/libfreetype.a"),
                            "-lm", "-luser32", "-lgdi32", "-lstdc++"]
            subprocess.run(command, cwd=ROOT, check=True)
            environment = dict(os.environ)
            environment["PATH"] = "D:/msys64/ucrt64/bin;" + environment.get("PATH", "")
            subprocess.run([str(executable), str(base / "fonts") + "/"], check=True, env=environment)
        print(f"{product}: font source and lifecycle verified", flush=True)
    print(f"MiSans exact-copy SHA256 {reference_hash}")


if __name__ == "__main__":
    main()
