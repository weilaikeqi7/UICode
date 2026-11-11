#!/usr/bin/env bash
set -eu

ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
TEST_DIR="$ROOT/tools/tests/language_manager"
if test "${1:-}" = compile-commands; then
    if test "$#" -ne 4; then
        printf 'Usage: %s compile-commands DATABASE PRODUCT present|absent\n' "$0" >&2
        exit 2
    fi
    node - "$2" "$3" "$4" <<'NODE'
const fs = require("fs");
const [database, product, expectation] = process.argv.slice(2);
const suffix = "/ui/core/language_manager.c";
const entries = JSON.parse(fs.readFileSync(database, "utf8"))
    .filter(entry => entry.file.replaceAll("\\", "/").endsWith(suffix));
if(entries.length !== 1 || !["present", "absent"].includes(expectation)) {
    throw new Error("Expected exactly one language_manager.c command and present|absent expectation");
}
const entry = entries[0];
const sourceRoot = entry.file.replaceAll("\\", "/").slice(0, -suffix.length);
const expectedDirectory = `${sourceRoot}/ui/product/${product}/lang/`;
const command = (entry.command || entry.arguments.join(" ")).replaceAll("\\", "");
const macro = "UI_SIMULATOR_LANG_PATH=";
const valid = expectation === "present"
    ? command.includes(`-D${macro}"${expectedDirectory}"`)
    : !command.includes(macro);
console.log(`COMPILE_COMMANDS product=${product} lang_fallback=${expectation} ${valid ? "PASS" : "FAIL"}`);
if(!valid) process.exit(1);
NODE
    exit
fi
SCRATCH=$(mktemp -d "${TMPDIR:-/tmp}/language_manager_test.XXXXXX")
trap 'rm -rf "$SCRATCH"' EXIT
mkdir -p "$SCRATCH/assets/lang" "$SCRATCH/ipc" "$SCRATCH/changed" "$SCRATCH/empty" "$SCRATCH/parser" "$SCRATCH/source"

for pack_dir in assets/lang ipc changed; do
    for index in 0 1; do
        printf 'language = Language%s\nlangType = Pack%s\nsetup = %s%s Settings\n' \
            "$index" "$index" "$pack_dir" "$index" > "$SCRATCH/$pack_dir/$index.txt"
    done
done
printf '\357\273\277[meta]\r\nlangId = 10\r\nlanguage = russian\r\nlangType = Russian\r\n; ignored = bad\r\n# ignored = bad\r\n/ ignored = bad\r\n[common]\r\nsetup = Old\r\nsetup = New=Value\r\nmultiline = Line1\\nLine2\r\nquoted = "Quoted\\tText"\r\nstandbyMinutesFormat = %%d min\r\nstandbyMinutesFormat_one = %%d min_one\r\nstandbyMinutesFormat_few = %%d min_few\r\nstandbyMinutesFormat_many = %%d min_many\r\nfinal = Last Line' > "$SCRATCH/parser/0valid.txt"
printf 'language = Second\nlangType = Second\nsetup = Second Settings\n' > "$SCRATCH/parser/1second.txt"
printf 'language = Invalid\nsetup = Invalid\n' > "$SCRATCH/parser/2invalid.txt"
printf 'language = English\nlangType = English\non = On\noff = Off\npseudoColor1 = White Hot\npseudoColor8 = Contour\nsetup = Settings\n' > "$SCRATCH/source/0english.txt"
printf 'language = Translated\nlangType = Translated\non = OnTranslated\noff = OffTranslated\npseudoColor1 = White Hot Translated\npseudoColor8 = ContourTranslated\nsetup = SettingsTranslated\n' > "$SCRATCH/source/1translated.txt"
printf 'language = Custom\nlangType = Custom\non = On\noff = Off\npseudoColor1 = White Hot\npseudoColor8 = Contour\nsetup = Settings\n' > "$SCRATCH/source/2englishrenamed.txt"

COMPILE_FLAGS=()
if test -n "${SIMULATOR_LANG_PATH:-}"; then
    COMPILE_FLAGS+=("-DUI_SIMULATOR_LANG_PATH=\"$SIMULATOR_LANG_PATH\"")
fi
"${CC:-gcc}" -std=c11 -Wall -Wextra -Werror "${COMPILE_FLAGS[@]}" \
    -I "$TEST_DIR/stubs" -I "$ROOT" \
    "${LANGUAGE_MANAGER_SOURCE:-$ROOT/ui/core/language_manager.c}" "$ROOT/ui/core/language_catalog.c" "$TEST_DIR/test.c" \
    -o "$SCRATCH/language_manager_test"
cd "$SCRATCH"
./language_manager_test "${1:-all}"
