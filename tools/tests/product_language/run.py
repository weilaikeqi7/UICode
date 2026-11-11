import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[3]
TEST_DIR = Path(__file__).resolve().parent


def function(text, signature):
    start = text.index(signature)
    cursor = text.index("{", start) + 1
    depth = 1
    while depth:
        depth += (text[cursor] == "{") - (text[cursor] == "}")
        cursor += 1
    return text[start:cursor]


LITERAL_PATTERNS = (
    r'bs7535_translate_(?:ui|literal)\(("(?:[^"\\]|\\.)*")',
    r",\s*(\"(?:[^\"\\]|\\.)*\")\s*,\s*MENU_ROW_",
    r"\.item\s*=\s*(\"(?:[^\"\\]|\\.)*\")",
    r"ui_app_set_title\([^,]+,\s*(\"(?:[^\"\\]|\\.)*\")",
    r"ui_app_set_text\([^,]+,\s*(\"(?:[^\"\\]|\\.)*\")",
    r"menu_row_set_item\([^,]+,\s*(\"(?:[^\"\\]|\\.)*\")",
    r"LanguageManager_TranslateUi\((\"(?:[^\"\\]|\\.)*\")",
    r"LanguageManager_TranslateLiteral\((\"(?:[^\"\\]|\\.)*\")",
)
LITERAL_BLOCKS = ("const char * messages[] = {", "const char * const names[] = {")


def english_literals(sources):
    """Collect every authored UI text (logical source) of one product."""
    found = []
    for text in sources:
        for pattern in LITERAL_PATTERNS:
            found += re.findall(pattern, text)
        for header in LITERAL_BLOCKS:
            start = text.find(header)
            if start < 0:
                continue
            found += re.findall(r'"(?:[^"\\]|\\.)*"', text[start:text.index("};", start)])
    unique = []
    seen = set()
    for literal in found:
        if literal == '""' or "%" in literal or literal in seen:
            continue
        seen.add(literal)
        unique.append(literal)
    return unique


def literal_table(literals):
    body = "".join(f"    {literal},\n" for literal in literals)
    return (
        "static const char * const s_english_literals[] = {\n"
        + body
        + "};\n"
        + "static const int s_english_literal_count =\n"
        + "    (int)(sizeof(s_english_literals) / sizeof(s_english_literals[0]));\n"
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--baseline-ref")
    parser.add_argument("--skip-source-checks", action="store_true")
    parser.add_argument("--product", choices=("bs7535", "zk1756"))
    args = parser.parse_args()

    def source(path):
        if args.baseline_ref:
            return subprocess.check_output(
                ["git", "show", f"{args.baseline_ref}:{path}"], cwd=ROOT
            ).decode("utf-8-sig")
        return (ROOT / path).read_text(encoding="utf-8-sig")

    for product in ((args.product,) if args.product else ("bs7535", "zk1756")):
        base = f"ui/product/{product}"
        builder = source(f"{base}/business/menu/builder/builder.c")
        subuilder = source(f"{base}/business/menu/builder/subuilder.c")
        app = source(f"{base}/business/app/ui_app.c")
        title_files = list((ROOT / base / "business").rglob("*.c"))
        translate_ui = "bs7535_translate_ui" if product == "bs7535" else "LanguageManager_TranslateUi"
        translate_literal = "bs7535_translate_literal" if product == "bs7535" else "LanguageManager_TranslateLiteral"
        if not args.skip_source_checks:
            init = function(app, "void ui_init(void)")
            assert init.index("LanguageManager_Load(") < init.index("menu_top_build();")
            assert init.index("menu_sub_build_all();") < init.index("LanguageManager_SetRelocalize(")
            assert init.index("LanguageManager_SetRelocalize(") < init.index("LanguageManager_Relocalize();")
            assert init.index("ui_app_set_title(") < init.index("LanguageManager_Init(")
            assert ".lang_path = NULL," in source(f"{base}/simulator.c")
            adapter = source(f"{base}/business/app/ui_ipc_adapter.c")
            assert "menu_row_set_item(MENU_ID_LRF, \"ON\");" in adapter
            assert "menu_row_set_item(MENU_ID_LRF, \"OFF\");" in adapter
            assert "menu_row_set_item(MENU_ID_IMGMODE, names[mode]);" in adapter
            for path in title_files:
                if path.name != "ui_app.c":
                    assert not re.search(r"lv_label_set_text\(ui_menu_\w+_title,", source(path.relative_to(ROOT).as_posix()))
            set_title = function(app, "void ui_app_set_title(")
            assert f"{translate_ui}(s_titles[" in set_title, "titles must use pack semantics"
            refresh = function(app, "void ui_app_refresh_switch(")
            assert f'{translate_literal}(checked ? "ON" : "OFF")' in refresh
            assert f"{translate_literal}(row_desc->item)" in subuilder, "submenu rows must keep the source literal"
            assert f"{translate_literal}(source)" in function(app, "void ui_app_set_text(")
            print(f"{product}: startup, IPC writers, simulator default and all focus-writer source checks passed", flush=True)

        record_start = builder.index("typedef struct {")
        record_end = builder.index("static lv_obj_t * s_windows")
        generated = builder[record_start:record_end]
        for signature in ("static menu_row_rec_t * find_rec(", "void menu_row_set_item(", "void menu_top_relocalize(void)"):
            generated += function(builder, signature) + "\n"
        generated += function(subuilder, "void menu_sub_apply_text(").replace("row_item_label(", "sub_row_item_label(")
        if "static struct {" in app:
            title_start = app.rfind("static struct {", 0, app.index("} s_titles[]"))
            generated += app[title_start:app.index("void ui_init(void)")]
        else:
            generated += "void ui_app_set_title(lv_obj_t * title, const char * text) { lv_label_set_text(title, text); }\n"
            generated += function(app, "static void ui_relocalize_ui(void)")
        if product == "bs7535":
            generated = '#include "ui/product/bs7535/business/app/ui_language.h"\n' + generated
        # The lightweight menu harness excludes playback; the real LVGL suite covers it.
        generated = generated.replace("    playback_page_relocalize();", "")
        generated += "\nstatic void check_focus_writers(void) {\n"
        writer_count = 0
        for path in title_files:
            text = source(path.relative_to(ROOT).as_posix())
            for title, literal in re.findall(r"(?:ui_app_set_title|lv_label_set_text)\((ui_menu_\w+_title), (\"[^\"]*\")\)", text):
                generated += f"ui_app_set_title({title}, {literal}); CHECK(strcmp({title}->text, LanguageManager_TranslateUi({literal})) == 0);\n"
                writer_count += 1
        generated += "}\n"
        assert writer_count >= 50
        literals = english_literals([source(path.relative_to(ROOT).as_posix()) for path in title_files])
        assert len(literals) >= 60, len(literals)
        with tempfile.TemporaryDirectory(prefix=f"{product}_language_") as temporary:
            scratch = Path(temporary)
            sparse = scratch / "sparse"
            sparse.mkdir()
            shutil.copyfile(ROOT / base / "lang/0chinese.txt", sparse / "0chinese.txt")
            (sparse / "1sparse.txt").write_text("language = Sparse\nlangType = Sparse\n", encoding="utf-8")
            (scratch / "product_functions.inc").write_text(generated, encoding="utf-8")
            (scratch / "english_literals.inc").write_text(literal_table(literals), encoding="utf-8")
            executable = scratch / "product_language_test.exe"
            subprocess.run([args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror",
                            f"-I{scratch}", f"-I{ROOT / 'tools/tests/language_manager/stubs'}",
                            f"-I{ROOT}", str(TEST_DIR / "test.c"),
                            str(ROOT / "ui/core/language_manager.c"),
                            str(ROOT / "ui/core/language_catalog.c"), "-o", str(executable)], check=True)
            subprocess.run([str(executable), str(ROOT / base / "lang"), str(sparse)], check=True)


if __name__ == "__main__":
    main()
