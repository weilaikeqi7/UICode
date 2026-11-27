from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from unified_host.packaging import build

PROJECT_ROOT = Path(__file__).resolve().parents[3]


class PackagingTests(unittest.TestCase):
    def test_required_build_inputs_exist(self):
        for key in build.PRODUCT_KEYS:
            exe = PROJECT_ROOT / "cmake-build" / "sim" / key / "Release" / "bin" / build.SIMULATORS[key]
            self.assertTrue(exe.is_file(), str(exe))
            for name in build.ASSET_DIRS:
                self.assertTrue((PROJECT_ROOT / "ui" / "products" / key / name).is_dir())
            self.assertTrue((build.TOOLS_ROOT / "tests" / (key + "_host") / "host_model.py").is_file())

    def test_spec_builds_a_windowed_relocatable_bundle(self):
        spec = (build.PACKAGE_ROOT / "packaging" / "unified_host.spec").read_text(encoding="utf-8")
        self.assertIn("console=False", spec)
        self.assertIn("pathex=[str(_tools_root)]", spec)
        self.assertNotIn("D:\\\\", spec)
        self.assertNotIn("D:/", spec)

    def test_stage_resources_creates_portable_layout(self):
        with tempfile.TemporaryDirectory(prefix="unified-host-layout-") as temp:
            output = Path(temp) / "UnifiedBSHost"
            (output / "_internal" / "unified_host").mkdir(parents=True)
            (output / "UnifiedBSHost.exe").write_bytes(b"MZ")
            build.stage_resources(output)
            build.verify_layout(output)
            config = (output / "config" / "products.json").read_text(encoding="utf-8")
            self.assertIn('"bs7535"', config)
            self.assertIn('"rg26c"', config)
            self.assertIn('"zk1756"', config)
            self.assertTrue((output / "README.txt").is_file())
            for key in build.PRODUCT_KEYS:
                for name in ("SDL2.dll", "SDL3.dll", "libiconv-2.dll", "libwinpthread-1.dll"):
                    self.assertTrue((output / "simulators" / key / "bin" / name).is_file(), name)

    def test_verify_layout_rejects_missing_files(self):
        with tempfile.TemporaryDirectory(prefix="unified-host-layout-") as temp:
            with self.assertRaises(RuntimeError):
                build.verify_layout(Path(temp))


if __name__ == "__main__":
    unittest.main()
