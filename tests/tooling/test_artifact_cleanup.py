"""Verify that generated build directories can be previewed and removed safely."""

from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]


class ArtifactCleanupTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="cortex-clean-tests-")
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        shutil.copytree(ROOT / "tools", self.root / "tools")
        self.build = self.root / "build"
        self.build.mkdir()
        for generated in ("course-abc123_4", "quickstart-Ab12Z9", "system-aB12z9",
                          "check-current-Xy12Z9"):
            (self.build / generated).mkdir()
        (self.build / "kernel-demo").mkdir()
        (self.build / "course-current-iOxKBO").mkdir()

    def run_clean(self, *args, code=0):
        command = [sys.executable, "-m", "tools.artifacts.clean", *args]
        result = subprocess.run(command, cwd=self.root, capture_output=True)
        self.assertEqual(result.returncode, code, result.stdout.decode() + result.stderr.decode())
        return result

    def test_default_preview_removes_nothing(self):
        output = self.run_clean().stdout
        self.assertIn(b"preview only", output)
        self.assertEqual(len([path for path in self.build.iterdir() if path.is_dir()]), 6)

    def test_kind_filter_and_apply_preserve_manual_directories(self):
        self.run_clean("--kind", "course", "--apply")
        self.assertFalse((self.build / "course-abc123_4").exists())
        self.assertTrue((self.build / "quickstart-Ab12Z9").is_dir())
        self.run_clean("--apply")
        self.assertEqual(sorted(path.name for path in self.build.iterdir()), ["course-current-iOxKBO", "kernel-demo"])


if __name__ == "__main__":
    unittest.main()
