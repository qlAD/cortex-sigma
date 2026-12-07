"""Check the course's local navigation and that both languages run the same labs."""

from functools import cache
import json
from pathlib import Path
import re
from urllib.parse import unquote


ROOT = Path(__file__).resolve().parents[1]
LINK = re.compile(r"\[[^\]\n]+\]\((?:<([^>\n]+)>|([^\s)\n]+))\)")
FENCE = re.compile(r"^```([^\n]*)\n(.*?)^```[ \t]*$", re.MULTILINE | re.DOTALL)


@cache
def read(path):
    return path.read_text(encoding="utf-8")


@cache
def anchors(path):
    text = FENCE.sub("", read(path))
    found = set(re.findall(r'<a\s+id="([^"]+)"', text))
    for title in re.findall(r"^#{1,6} (.+)$", text, re.MULTILINE):
        title = re.sub(r"[^\w\- ]", "", title.lower())
        found.add(title.replace(" ", "-"))
    return found


def code(path):
    return [(lang, body) for lang, body in FENCE.findall(read(path)) if lang in {"bash", "gdb"}]


def check_links(path):
    for match in LINK.finditer(FENCE.sub("", read(path))):
        url = match[1] or match[2]
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", url):
            continue
        location, _, fragment = url.partition("#")
        dest = (path.parent / unquote(location)).resolve() if location else path
        assert dest.is_relative_to(ROOT) and dest.exists(), f"{path.relative_to(ROOT)}: missing {url}"
        if fragment and dest.suffix == ".md":
            assert unquote(fragment) in anchors(dest), f"{path.relative_to(ROOT)}: missing anchor {url}"


def main():
    readme = ROOT / "README.md"
    chinese = ROOT / "README.zh-CN.md"
    assert code(readme) == code(chinese), "quickstart commands differ by language"
    paths = [readme, chinese, ROOT / "CONTRIBUTING.md", ROOT / "docs/reproducibility.md",
             ROOT / "docs/launch-checklist.md", ROOT / "learn/README.md", ROOT / "learn/README.zh-CN.md"]
    course = json.loads(read(ROOT / "learn/course.json"))
    assert len(course) == 19, "expected all 19 lessons"
    book = ROOT / "Cortex-Σ 从零到一橙皮书.md"
    for i, lesson in enumerate(course, 1):
        folder = ROOT / "learn" / lesson["unit"]
        en, zh = folder / "README.md", folder / "README.zh-CN.md"
        assert len(code(en)) >= 1 and code(en) == code(zh), f"lesson {i:02}: command blocks differ or are absent"
        for name, page in (("README.md", en), ("README.zh-CN.md", zh)):
            assert f"{lesson['unit']}/{name}" in read(ROOT / "learn" / name), f"lesson {i:02}: not in index"
            assert f"#lab-ch{i:02}" in read(page), f"lesson {i:02}: missing optional book link"
            sha = lesson["snapshot"]
            if sha and i != 1:
                assert sha in read(page), f"lesson {i:02}: missing pinned snapshot"
                assert sha[:7] in read(book), f"lesson {i:02}: snapshot drift from book"
        paths.extend([en, zh])
    for path in paths:
        check_links(path)
    print("[learn] 19 paired lesson pages, shared commands and local links passed")


if __name__ == "__main__":
    main()
