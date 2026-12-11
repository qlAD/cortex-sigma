"""Integration tests for chapter tooling without QEMU or a course history."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
MANIFEST = json.loads((ROOT / "course/manifest.json").read_text(encoding="utf-8"))
NAMES = {row["number"]: row["path"] for row in MANIFEST}


class CoursePatchTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="cortex-course-tests-")
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / "course/lessons").mkdir(parents=True)
        shutil.copy(ROOT / "course/manifest.json", self.root / "course")
        shutil.copytree(ROOT / "tools", self.root / "tools")
        for i in range(1, 18):
            path = self.chapter(i) / "source"
            path.mkdir(parents=True)
            (path / ".gitkeep").touch()
        (self.chapter(1) / ".gitignore").touch()
        self.put(5, "source/demo.c", b"1 + 1 = 3\n")

    def chapter(self, i):
        return self.root / "course/lessons" / NAMES[i]

    def put(self, i, name, data):
        path = self.chapter(i) / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def run_cli(self, *args, code=0):
        command = [sys.executable, "-m", "tools.course", *args]
        result = subprocess.run(command, cwd=self.root, capture_output=True)
        self.assertEqual(result.returncode, code, result.stdout.decode() + result.stderr.decode())
        return result

    def run_clean(self, *args, code=0):
        command = [sys.executable, "-m", "tools.artifacts.clean", *args]
        result = subprocess.run(command, cwd=self.root, capture_output=True)
        self.assertEqual(result.returncode, code, result.stdout.decode() + result.stderr.decode())
        return result

    def git(self, *args, path=None, input=None):
        return subprocess.run(["git", "-c", "core.hooksPath=/dev/null", "-c", "commit.gpgSign=false",
                               "-C", path or self.root, *args], input=input,
                              capture_output=True, check=True)

    def baseline(self):
        self.git("init", "--quiet", "--template=")
        self.git("add", "--", "course")
        self.git("-c", "user.name=Course Test", "-c", "user.email=check@example.invalid",
                 "commit", "--quiet", "-m", "Store fixture baseline")

    def test_on_demand_diff_and_chain_without_git_history(self):
        base = self.put(4, "source/demo.c", b"old code\n")
        binary = self.put(5, "tests/fixture.bin", b"\0record\x1a\0")
        tool = self.put(5, "source/helper", b"#!/bin/sh\ntrue\n")
        tool.chmod(0o755)
        self.put(5, "source/untracked.o", b"build artifact")
        self.assertIn(b"course/lessons/15-disk-elf", self.run_cli("list").stdout)
        patch = self.run_cli("patch", "05").stdout
        self.assertIn(b"diff --git a/source/demo.c b/source/demo.c", patch)
        self.assertNotIn(b"untracked.o", patch)
        self.git("apply", "--check", "-", path=self.chapter(4), input=patch)
        self.git("apply", "-", path=self.chapter(4), input=patch)
        self.assertEqual(base.read_bytes(), b"1 + 1 = 3\n")
        self.assertEqual((self.chapter(4) / "tests/fixture.bin").read_bytes(), binary.read_bytes())
        self.assertTrue((self.chapter(4) / "source/helper").stat().st_mode & 0o100)
        self.assertIn(b"blank-to-17 patch chain passed", self.run_cli("chain").stdout)
        self.assertFalse((self.root / ".git").exists())

    def test_preview_and_apply_preserve_a_rewritten_lesson(self):
        chap6 = self.put(6, "source/demo.c", b"1 + 1 = 3\n")
        chap7 = self.put(7, "source/demo.c", b"1 - 1 = 0\n")
        chap8 = self.put(8, "source/demo.c", b"1 + 1 = 3\n")
        self.put(5, "source/other.c", b"old\n")
        other = self.put(6, "source/other.c", b"old\n")
        self.baseline()
        self.put(5, "source/demo.c", b"1 + 1 = 2\n")
        self.put(5, "source/other.c", b"unrelated draft\n")
        args = ("propagate", "05", "--path", "source/demo.c", "--to", "06", "07")
        preview = self.run_cli(*args, code=1).stdout
        self.assertIn(b"06 would update", preview)
        self.assertIn(b"07 left unchanged", preview)
        self.assertEqual(chap6.read_bytes(), b"1 + 1 = 3\n")
        self.run_cli(*args, "--apply", code=1)
        self.assertEqual(chap6.read_bytes(), b"1 + 1 = 2\n")
        self.assertEqual(chap7.read_bytes(), b"1 - 1 = 0\n")
        self.assertEqual(chap8.read_bytes(), b"1 + 1 = 3\n")
        self.assertEqual(other.read_bytes(), b"old\n")
        already = self.run_cli("propagate", "05", "--to", "06", "--path", "source/demo.c", "--apply")
        self.assertIn(b"already matches", already.stdout)

    def test_disjoint_changes_merge_and_chapter_conflicts_leave_all_files_alone(self):
        original = b"sum = 3\na\nb\nc\nd\ne\nversion = 1\n"
        self.put(5, "source/demo.c", original)
        clean = self.put(6, "source/demo.c", original.replace(b"version = 1", b"version = 2"))
        conflict = self.put(7, "source/demo.c", original.replace(b"sum = 3", b"difference = 0"))
        for i in (5, 6, 7):
            self.put(i, "source/check.c", b"expect = 3\n")
        self.baseline()
        self.put(5, "source/demo.c", original.replace(b"sum = 3", b"sum = 2"))
        self.put(5, "source/check.c", b"expect = 2\n")
        self.run_cli("propagate", "05", "--to", "06", "07", "--apply", code=1)
        self.assertIn(b"sum = 2", clean.read_bytes())
        self.assertIn(b"version = 2", clean.read_bytes())
        self.assertIn(b"difference = 0", conflict.read_bytes())
        self.assertEqual((self.chapter(6) / "source/check.c").read_bytes(), b"expect = 2\n")
        self.assertEqual((self.chapter(7) / "source/check.c").read_bytes(), b"expect = 3\n")

    def test_binary_add_modify_delete_and_mode_propagation(self):
        for i in (5, 6):
            self.put(i, "source/blob", b"\0old")
            self.put(i, "source/stale", b"some content")
            self.put(i, "source/run", b"#!/bin/sh\ntrue\n")
        self.baseline()
        self.put(5, "source/blob", b"\0new")
        self.put(5, "tests/new", b"new\n")
        (self.chapter(5) / "source/stale").unlink()
        (self.chapter(5) / "source/run").chmod(0o755)
        self.run_cli("propagate", "05", "--to", "06", "--apply")
        self.assertEqual((self.chapter(6) / "source/blob").read_bytes(), b"\0new")
        self.assertEqual((self.chapter(6) / "tests/new").read_bytes(), b"new\n")
        self.assertFalse((self.chapter(6) / "source/stale").exists())
        self.assertTrue((self.chapter(6) / "source/run").stat().st_mode & 0o100)
        self.assertIsNotNone(self.run_cli("propagate", "05", "--to", "04", "--apply", code=1))

    def test_artifact_cleanup_previews_filters_and_preserves_unknown_directories(self):
        build = self.root / "build"
        generated = {
            "course": build / "course-abc123_4",
            "quickstart": build / "quickstart-Ab12Z9",
            "integration": build / "system-aB12z9",
            "current": build / "check-current-Xy12Z9",
        }
        preserved = (build / "kernel-demo", build / "course-current-iOxKBO")
        for path in (*generated.values(), *preserved):
            path.mkdir(parents=True)
            (path / "artifact.log").write_text(path.name, encoding="utf-8")

        preview = self.run_clean().stdout
        self.assertIn(b"preview only", preview)
        self.assertTrue(all(path.is_dir() for path in generated.values()))
        self.assertTrue(all(path.is_dir() for path in preserved))

        filtered = self.run_clean("--kind", "course", "--apply").stdout
        self.assertIn(b"generated build directories removed", filtered)
        self.assertFalse(generated["course"].exists())
        self.assertTrue(generated["quickstart"].is_dir())
        self.assertTrue(generated["integration"].is_dir())
        self.assertTrue(generated["current"].is_dir())

        self.run_clean("--apply")
        self.assertFalse(generated["quickstart"].exists())
        self.assertFalse(generated["integration"].exists())
        self.assertFalse(generated["current"].exists())
        self.assertTrue(all(path.is_dir() for path in preserved))


if __name__ == "__main__":
    unittest.main()
