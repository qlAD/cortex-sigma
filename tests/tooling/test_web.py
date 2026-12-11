"""Verify the static site builder without QEMU or a browser."""

from html.parser import HTMLParser
import importlib.util
import json
from pathlib import Path
import re
import tempfile
import unittest
from urllib.parse import unquote, urlsplit

from tools.book.check_links import ROOT, anchors, prose
from tools.course.manifest import load_manifest
from tools.web.summary import all_entries, load_summary


HAS_MARKDOWN = importlib.util.find_spec("markdown") is not None
ID = re.compile(r'\bid="([^"]+)"')


class LinkCollector(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []

    def handle_starttag(self, tag, attrs):
        values = dict(attrs)
        if tag == "a" and values.get("href"):
            self.links.append(values["href"])
        elif tag in {"link", "script", "img"}:
            for name in ("href", "src"):
                if values.get(name):
                    self.links.append(values[name])


def collected_links(path: Path) -> list[str]:
    parser = LinkCollector()
    parser.feed(path.read_text(encoding="utf-8"))
    parser.close()
    return parser.links


@unittest.skipUnless(HAS_MARKDOWN, "python3-markdown is required to build the site")
class WebBuildTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from tools.web.build import build_site

        (ROOT / "build").mkdir(exist_ok=True)
        cls.tmp = tempfile.TemporaryDirectory(
            prefix="cortex-web-tests-", dir=ROOT / "build"
        )
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.site = Path(cls.tmp.name) / "site"
        cls.count = build_site(cls.site)

    def test_summary_covers_the_manifest(self):
        home, parts = load_summary()
        entries = all_entries(home, parts)
        self.assertEqual(len(parts), 3)
        self.assertEqual(len(entries), 30)
        course = load_manifest()
        lesson_entries = [
            entry for entry in entries if entry.href.startswith("lessons/")
        ]
        self.assertEqual(len(lesson_entries), 19)
        for number, row in course.items():
            expected = f"lessons/{number:02}-{row['slug']}.md"
            self.assertTrue(
                any(entry.href == expected for entry in lesson_entries),
                f"missing SUMMARY entry for lesson {number:02}",
            )

    def test_heading_ids_match_the_link_checker(self):
        from tools.web.render import heading_ids

        home, parts = load_summary()
        for entry in all_entries(home, parts):
            with self.subTest(source=entry.href):
                generated = set(heading_ids(entry.source))
                explicit = set(re.findall(r'<a\s+id="([^"]+)"', prose(entry.source)))
                self.assertEqual(generated | explicit, anchors(entry.source))

    def test_every_source_becomes_a_page(self):
        self.assertEqual(self.count, 30)
        home, parts = load_summary()
        for entry in all_entries(home, parts):
            with self.subTest(source=entry.href):
                self.assertTrue(
                    (self.site / "book" / entry.output).is_file(),
                    f"missing rendered page for {entry.href}",
                )
        self.assertTrue((self.site / "index.html").is_file())
        self.assertTrue((self.site / "404.html").is_file())
        self.assertTrue((self.site / "book/search-index.json").is_file())

    def test_home_page_lists_every_lesson(self):
        page = (self.site / "index.html").read_text(encoding="utf-8")
        self.assertIn("Cortex-Σ", page)
        for row in load_manifest().values():
            self.assertIn(row["title"], page)

    def test_details_tables_are_rendered(self):
        page = (self.site / "book/index.html").read_text(encoding="utf-8")
        self.assertIn("查看原始提交和归档证据", page)
        self.assertGreaterEqual(page.count("<table>"), 2)
        self.assertNotIn("| --- |", page)

    def test_search_index_has_all_entries(self):
        rows = json.loads(
            (self.site / "book/search-index.json").read_text(encoding="utf-8")
        )
        self.assertEqual(len(rows), 30)
        for row in rows:
            self.assertEqual(set(row), {"title", "url", "text"})
            self.assertTrue(row["title"])
            self.assertTrue(row["url"].endswith(".html"))
            self.assertTrue(row["text"])

    def test_repository_links_point_at_github(self):
        page = (self.site / "book/index.html").read_text(encoding="utf-8")
        self.assertIn(
            "https://github.com/qlAD/cortex-sigma/tree/main/course/lessons/01-setup",
            page,
        )
        self.assertIn("https://github.com/qlAD/cortex-sigma/blob/main/README.md", page)

    def test_generated_links_resolve(self):
        ids = {}
        for path in self.site.rglob("*.html"):
            text = path.read_text(encoding="utf-8")
            ids[path.resolve()] = set(ID.findall(text))
        html_pages = list(self.site.rglob("*.html"))
        self.assertTrue(html_pages)
        for page in html_pages:
            for link in collected_links(page):
                if link.startswith(
                    ("http://", "https://", "mailto:", "tel:", "data:")
                ):
                    continue
                parts = urlsplit(link)
                fragment = unquote(parts.fragment)
                location = unquote(parts.path)
                target = (
                    (page.parent / location).resolve()
                    if location
                    else page.resolve()
                )
                with self.subTest(page=page.relative_to(self.site), link=link):
                    self.assertTrue(target.exists(), f"missing target: {link}")
                    if location.endswith(".md"):
                        self.fail(f"generated page still links to Markdown: {link}")
                    if fragment and target.suffix == ".html":
                        self.assertIn(
                            fragment,
                            ids.get(target, set()),
                            f"missing anchor: {link}",
                        )
                    if target.is_dir():
                        self.assertTrue(
                            (target / "index.html").is_file(),
                            f"directory link without index: {link}",
                        )


if __name__ == "__main__":
    unittest.main()
