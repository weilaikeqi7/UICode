import argparse
from pathlib import Path
import re
import importlib.util
import sys
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--cc', default='gcc')
    parser.add_argument('--product', choices=['bs7535'], default='bs7535')
    parser.add_argument('--build-dir', default='cmake-build-debug-mingw-bs7535')
    args = parser.parse_args()
    build = ROOT / args.build_dir
    ninja = (build / 'build.ninja').read_text()
    includes = re.search(r'build ui/CMakeFiles/ui_app.dir/product/bs7535/business/app/ui_app.c.obj:.*?\n  INCLUDES = (.*)', ninja, re.S).group(1).splitlines()[0]
    import shlex
    flags = shlex.split(includes.replace('\\', '/'))
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location('product_language', ROOT / 'tools/tests/product_language/run.py')
    audit = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(audit)
    sources = [p.read_text(encoding='utf-8-sig') for p in (ROOT / 'ui/product/bs7535/business').rglob('*.c')]
    literals = audit.english_literals(sources)
    for text in sources:
        literals += re.findall(r'\.text\s*=\s*("[^"\n]+")', text)
        literals += re.findall(r'\.title\s*=\s*("[^"\n]+")', text)
    literals = sorted(set(literals))
    with tempfile.TemporaryDirectory(prefix='bs7535_language_') as directory:
        exe = Path(directory) / 'test.exe'
        (Path(directory) / 'english_literals.inc').write_text(audit.literal_table(literals), encoding='utf-8')
        command = [args.cc, '-std=gnu11', '-DLV_CONF_INCLUDE_SIMPLE', '-DLV_LVGL_H_INCLUDE_SIMPLE', '-DLV_KCONFIG_IGNORE',
                   *flags, "-I" + directory, str(Path(__file__).with_name('test.c')),
                   str(ROOT / 'ui/core/language_catalog.c'), '-Wl,--start-group',
                   str(build / 'ui/libui_app.a'), str(build / 'lvgl/liblvgl.a'), str(build / 'freetype/libfreetype.a'),
                   '-Wl,--end-group', '-lSDL2', '-lwinmm', '-lws2_32', '-lgdi32', '-o', str(exe)]
        subprocess.run(command, check=True)
        for fresh in range(3):
            result = subprocess.run([str(exe), str(ROOT / 'ui/product/bs7535/lang'), str(ROOT / 'ui/product/bs7535/fonts') + '/', str(fresh)], capture_output=True, text=True, encoding="utf-8", errors="replace")
            if result.returncode:
                print(result.stdout[-2000:])
                print(result.stderr)
                raise SystemExit(result.returncode)
            print(f"fresh language {fresh}: {result.stdout.splitlines()[-1]}")

if __name__ == '__main__':
    main()
