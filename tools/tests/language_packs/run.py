import argparse
import importlib.util
import os
from pathlib import Path
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[3]
TEST_DIR = Path(__file__).resolve().parent
METADATA = {"language", "langType"}
OPTIONAL_METADATA = {"langId"}
ALL_METADATA = METADATA | OPTIONAL_METADATA


def unescape_value(raw: str) -> str:
    if len(raw) >= 2 and raw[0] == '"' and raw[-1] == '"':
        raw = raw[1:-1]
    out = []
    i = 0
    while i < len(raw):
        if raw[i] == "\\" and i + 1 < len(raw):
            nxt = raw[i + 1]
            if nxt == "n":
                out.append("\n")
            elif nxt == "r":
                out.append("\r")
            elif nxt == "t":
                out.append("\t")
            elif nxt == "\\":
                out.append("\\")
            elif nxt == '"':
                out.append('"')
            else:
                out.append(nxt)
            i += 2
        else:
            out.append(raw[i])
            i += 1
    return "".join(out)


def entries(path, allow_duplicates=False):
    result = {}
    duplicates = []
    for number, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        line = line.strip()
        if not line or line.startswith(("#", ";", "/")) or (line.startswith("[") and line.endswith("]")):
            continue
        assert "=" in line, f"{path}:{number}: missing separator"
        key, value = (part.strip() for part in line.split("=", 1))
        value = unescape_value(value)
        assert key and value, f"{path}:{number}: empty key/value"
        if key in result:
            duplicates.append(key)
            assert allow_duplicates, f"{path}:{number}: duplicate {key}"
        result[key] = value
    assert METADATA <= result.keys(), f"{path}: missing metadata"
    meta_count = len(result.keys() & ALL_METADATA)
    print(f"{path.parent.parent.name} {path.name}: {len(result)} unique keys, {len(result) - meta_count} body keys, "
          f"duplicates last-wins={duplicates}", flush=True)
    return result


def literal(value):
    return '"' + "".join(f"\\{byte:03o}" for byte in value.encode("utf-8")) + '"'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--product", choices=("bs7535", "zk1756"))
    args = parser.parse_args()
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("product_fonts", ROOT / "tools/tests/product_fonts/run.py")
    font_tools = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(font_tools)
    for product in ((args.product,) if args.product else ("bs7535", "zk1756")):
        base = ROOT / "ui/product" / product
        english = entries(base / "lang/1english.txt", allow_duplicates=True)
        canonical = [key for key in english if key not in ALL_METADATA]
        coverage = set.intersection(*(font_tools.codepoints(path) for path in (base / "fonts").glob("Webnar-*.ttf")))
        coverage |= font_tools.codepoints(base / "fonts/MiSans-Regular.ttf")
        packs = {}
        for path in sorted((base / "lang").glob("*.txt")):
            values = entries(path, allow_duplicates=True)
            unknown = sorted(key for key in values if key not in english)
            assert not unknown, f"{path}: keys absent from the English manifest {unknown[:5]}"
            fallback = sorted(key for key in canonical if key not in values)
            meta_count = len(values.keys() & ALL_METADATA)
            print(f"{product} {path.name}: {len(values) - meta_count} body keys, "
                  f"{len(fallback)} fall back to English", flush=True)
            if path.name.startswith("1"):
                assert not fallback, f"{path}: source pack must be complete"
            packs[path.name] = values
            if path.name.startswith("1"):
                continue
            unchanged = sorted(key for key in values.keys() - ALL_METADATA if values[key] == english[key])
            print(f"{product} {path.name}: English-identical body values {unchanged}", flush=True)
            needed = {ord(letter) for value in values.values() for letter in value if not letter.isspace()}
            missing = needed - coverage
            assert not missing, f"{path}: unsupported glyphs " + " ".join(f"U+{point:04X}" for point in sorted(missing))
            print(f"{product} {path.name}: {len(needed)} codepoints, all covered by Webnar+MiSans", flush=True)
        generated = ""
        for index, (filename, values) in enumerate(packs.items()):
            generated += f"static const expected_entry_t entries_{index}[] = {{\n"
            for key, value in values.items():
                if key not in ALL_METADATA:
                    generated += "{" + literal(key) + ", " + literal(value) + "},\n"
            generated += "};\n"
            longest = max(len(value.encode("utf-8")) for key, value in values.items() if key not in ALL_METADATA)
            print(f"{product} {filename}: longest expected body value {longest} UTF-8 bytes", flush=True)
        generated += "static const expected_pack_t packs[] = {\n"
        for index, (filename, values) in enumerate(packs.items()):
            meta_count = len(values.keys() & ALL_METADATA)
            generated += "{" + ", ".join((literal(filename), literal(values["language"]),
                literal(values["langType"]), f"entries_{index}", str(len(values) - meta_count))) + "},\n"
        generated += "};\n"
        with tempfile.TemporaryDirectory(prefix=f"{product}_packs_") as directory:
            scratch = Path(directory)
            (scratch / "pack_expectations.h").write_text(generated, encoding="utf-8")
            executable = scratch / "language_packs.exe"
            subprocess.run([args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(scratch),
                "-I", str(ROOT / "tools/tests/language_manager/stubs"), "-I", str(ROOT),
                str(TEST_DIR / "test.c"), str(ROOT / "ui/core/language_manager.c"),
                str(ROOT / "ui/core/language_catalog.c"), "-o", str(executable)], check=True)
            subprocess.run([str(executable), str(base / "lang")], check=True)


if __name__ == "__main__":
    main()
