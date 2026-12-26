from __future__ import annotations

import stat
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from unified_host.packaging import build


class BundleReplacementTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.output = self.root / "UnifiedBSHost"
        self.output.mkdir()
        self.old_file = self.output / "readonly.png"
        self.old_file.write_bytes(b"old")
        self.old_file.chmod(stat.S_IREAD)
        self.built = self.root / "new"
        self.built.mkdir()
        (self.built / "UnifiedBSHost.exe").write_bytes(b"new")

    def test_clean_replaces_bundle_with_readonly_file(self):
        build.replace_bundle(self.built, self.output, clean=True)

        self.assertEqual((self.output / "UnifiedBSHost.exe").read_bytes(), b"new")
        self.assertFalse(self.old_file.exists())
        self.assertFalse(list(self.root.glob("UnifiedBSHost.previous-*")))

    def test_existing_output_is_retained_if_staging_fails(self):
        def fake_build(command, cwd):
            output = Path(command[command.index("--distpath") + 1]) / "UnifiedBSHost"
            output.mkdir(parents=True)
            (output / "UnifiedBSHost.exe").write_bytes(b"new")

        with patch.object(build, "run", side_effect=fake_build), \
             patch.object(build, "stage_resources", side_effect=OSError("resource staging failed")):
            with self.assertRaisesRegex(OSError, "resource staging failed"):
                build.build_bundle(self.output, clean=True)

        self.assertEqual(self.old_file.read_bytes(), b"old")
        self.assertFalse((self.output / "UnifiedBSHost.exe").exists())
        self.assertFalse(list(self.root.glob("UnifiedBSHost.previous-*")))

    def test_existing_output_is_restored_if_install_fails(self):
        real_rename = Path.rename

        def fail_install(source, target):
            if source == self.built:
                raise PermissionError("destination unavailable")
            return real_rename(source, target)

        with patch.object(Path, "rename", fail_install):
            with self.assertRaisesRegex(PermissionError, "destination unavailable"):
                build.replace_bundle(self.built, self.output, clean=True)

        self.assertEqual(self.old_file.read_bytes(), b"old")
        self.assertTrue((self.built / "UnifiedBSHost.exe").is_file())
        self.assertFalse(list(self.root.glob("UnifiedBSHost.previous-*")))

    def test_existing_output_is_preserved_when_move_is_blocked(self):
        real_rename = Path.rename

        def fail_move(source, target):
            if source == self.output:
                raise PermissionError("in use")
            return real_rename(source, target)

        with patch.object(Path, "rename", fail_move):
            with self.assertRaisesRegex(RuntimeError, "Close UnifiedBSHost"):
                build.replace_bundle(self.built, self.output, clean=True)

        self.assertEqual(self.old_file.read_bytes(), b"old")
        self.assertTrue((self.built / "UnifiedBSHost.exe").is_file())
        self.assertFalse(list(self.root.glob("UnifiedBSHost.previous-*")))


if __name__ == "__main__":
    unittest.main()