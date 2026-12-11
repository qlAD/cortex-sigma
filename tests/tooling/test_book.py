"""Verify book structure, lesson index links, and reference paths."""

import unittest

from tools.book.check_links import ROOT, anchors, check_links, markdown_files, prose
from tools.course.manifest import LESSONS, load_manifest


BOOK_SOURCE = ROOT / "book/src"


class BookTests(unittest.TestCase):
    def test_all_markdown_links_resolve(self):
        for path in markdown_files():
            with self.subTest(path=path.relative_to(ROOT)):
                check_links(path)

    def test_every_lesson_has_anchors_and_an_index_entry(self):
        index = prose(BOOK_SOURCE / "README.md").split('<a id="chapter-index"></a>', 1)[1].split(
            '<a id="historical-snapshots"></a>', 1
        )[0]
        course = load_manifest()
        for number, row in course.items():
            chapter = BOOK_SOURCE / "lessons" / f"{number:02}-{row['slug']}.md"
            self.assertTrue(chapter.is_file(), f"missing book chapter {chapter}")
            found = anchors(chapter)
            self.assertIn(f"lab-ch{number:02}", found)
            self.assertIn(f"verify-ch{number:02}", found)
            entry = next((line for line in index.splitlines()
                          if f"](lessons/{chapter.name}#lab-ch{number:02})" in line), "")
            self.assertIn(f"#verify-ch{number:02}", entry, f"chapter {number:02}: missing index link")

    def test_reference_paths_match_the_manifest(self):
        course = load_manifest()
        self.assertFalse(list(LESSONS.rglob("README*.md")), "keep teaching material in book/")
        for number in range(1, 18):
            tree = LESSONS / course[number]["path"]
            if number == 1:
                self.assertTrue((tree / ".gitignore").is_file())
                self.assertTrue(all((tree / scope / ".gitkeep").is_file()
                                    for scope in ("source", "tests", "benchmarks")))
            else:
                self.assertTrue((tree / "source/Makefile").is_file())
        self.assertFalse((LESSONS / "18-release").exists())
        self.assertFalse((LESSONS / "19-architecture").exists())

    def test_appendix_anchors_are_explicit(self):
        for letter in "abcde":
            matches = [path for path in (BOOK_SOURCE / "appendices").glob("*.md")
                       if f'<a id="appendix-{letter}"></a>' in prose(path)]
            self.assertEqual(len(matches), 1, f"appendix {letter.upper()} needs one explicit anchor")


if __name__ == "__main__":
    unittest.main()
