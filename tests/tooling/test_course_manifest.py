"""Verify the course manifest and reference-tree structure."""

import unittest

from tools.course.lesson_checks import CHECKS
from tools.course.manifest import LESSONS, load_manifest, lesson_tree


class CourseManifestTests(unittest.TestCase):
    def test_manifest_has_all_lessons_and_valid_checkers(self):
        course = load_manifest()
        self.assertEqual(list(course), list(range(1, 20)))
        for number, row in course.items():
            self.assertIn(row["checker"], CHECKS if number != 18 else {"release": None})

    def test_source_lessons_and_reuse_are_resolvable(self):
        course = load_manifest()
        for number in range(1, 18):
            self.assertEqual(lesson_tree(course, number), LESSONS / course[number]["path"])
        self.assertEqual(lesson_tree(course, 19), LESSONS / course[15]["path"])
        with self.assertRaises(ValueError):
            lesson_tree(course, 18)

    def test_starter_contains_only_the_three_empty_scopes(self):
        course = load_manifest()
        starter = lesson_tree(course, 1)
        self.assertTrue((starter / ".gitignore").is_file())
        for name in ("source", "tests", "benchmarks"):
            self.assertEqual([path.name for path in (starter / name).iterdir()], [".gitkeep"])


if __name__ == "__main__":
    unittest.main()
