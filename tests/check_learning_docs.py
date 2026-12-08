"""Keep the Orange Book, its 19 chapter anchors, and the reference paths aligned."""

from functools import cache
import json
from pathlib import Path
import re
from urllib.parse import unquote


ROOT = Path(__file__).resolve().parents[1]
BOOK = ROOT / "Cortex-Σ 从零到一橙皮书.md"
LINK = re.compile(r"\[[^\]\n]+\]\((?:<([^>\n]+)>|([^\s)\n]+))\)")
FENCE = re.compile(r"^```[^\n]*\n.*?^```[ \t]*$", re.MULTILINE | re.DOTALL)


@cache
def prose(path):
    return FENCE.sub("", path.read_text(encoding="utf-8"))


@cache
def anchors(path):
    text = prose(path)
    explicit = re.findall(r'<a\s+id="([^"]+)"', text)
    assert len(explicit) == len(set(explicit)), f"{path.relative_to(ROOT)}: duplicate explicit anchors"
    found = set(explicit)
    for title in re.findall(r"^#{1,6} (.+)$", text, re.MULTILINE):
        slug = re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")
        # GitHub suffixes repeated heading slugs; explicit IDs above are stable.
        candidate = slug
        index = 1
        while candidate in found:
            candidate = f"{slug}-{index}"
            index += 1
        found.add(candidate)
    return found


def check_links(path):
    for match in LINK.finditer(prose(path)):
        url = match[1] or match[2]
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", url):
            continue
        location, _, fragment = url.partition("#")
        dest = (path.parent / unquote(location)).resolve() if location else path
        assert dest.is_relative_to(ROOT) and dest.exists(), f"{path.relative_to(ROOT)}: missing {url}"
        if fragment and dest.suffix == ".md":
            assert unquote(fragment) in anchors(dest), f"{path.relative_to(ROOT)}: missing anchor {url}"


def main():
    paths = [ROOT / "README.md", BOOK, ROOT / "CONTRIBUTING.md", *(ROOT / "docs").glob("*.md")]
    course = json.loads((ROOT / "learn/course.json").read_text(encoding="utf-8"))
    assert len(course) == 19, "expected all 19 chapters"
    assert not list((ROOT / "learn").rglob("README*.md")), "keep teaching material in the Orange Book"
    chapter_index = prose(BOOK).split('<a id="chapter-index"></a>', 1)[1].split(
        '<a id="historical-snapshots"></a>', 1
    )[0]
    for i, chapter in enumerate(course, 1):
        folder = ROOT / "learn" / chapter["unit"]
        assert f"lab-ch{i:02}" in anchors(BOOK) and f"verify-ch{i:02}" in anchors(BOOK)
        entry = next((line for line in chapter_index.splitlines() if f"](#lab-ch{i:02})" in line), "")
        assert f"](#verify-ch{i:02})" in entry, f"chapter {i:02}: missing index or check link"
        if i == 18:
            assert not folder.exists() and "(scripts/release-practice.sh)" in entry
        elif i == 19:
            assert not folder.exists() and chapter["reuse"] == 15
            assert f"(learn/{course[14]['unit']}/)" in entry
        else:
            assert f"({folder.relative_to(ROOT).as_posix()}/)" in entry
            if i == 1:
                assert (folder / ".gitignore").is_file(), "lesson 01 needs the starter ignore rules"
                assert all((folder / name / ".gitkeep").is_file() for name in ("source", "tests", "benchmarks"))
            else:
                assert (folder / "source/Makefile").is_file(), f"chapter {i:02}: missing chapter Makefile"
    for path in paths:
        check_links(path)
    print("[learn] Orange Book links, 19 chapter anchors and reference paths passed")


if __name__ == "__main__":
    main()
