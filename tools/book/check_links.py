"""Validate repository-local Markdown links and anchors."""

from functools import cache
from pathlib import Path
import re
from urllib.parse import unquote


ROOT = Path(__file__).resolve().parents[2]
LINK = re.compile(r"\[[^\]\n]+\]\((?:<([^>\n]+)>|([^\s)\n]+))\)")
FENCE = re.compile(r"^```[^\n]*\n.*?^```[ \t]*$|^~~~[^\n]*\n.*?^~~~[ \t]*$",
                   re.MULTILINE | re.DOTALL)


@cache
def prose(path):
    return FENCE.sub("", path.read_text(encoding="utf-8"))


@cache
def anchors(path):
    text = prose(path)
    explicit = re.findall(r'<a\s+id="([^"]+)"', text)
    if len(explicit) != len(set(explicit)):
        raise ValueError(f"{path.relative_to(ROOT)}: duplicate explicit anchors")
    found = set(explicit)
    for title in re.findall(r"^#{1,6} (.+)$", text, re.MULTILINE):
        slug = re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")
        candidate = slug
        index = 1
        while candidate in found:
            candidate = f"{slug}-{index}"
            index += 1
        found.add(candidate)
    return found


def markdown_files():
    roots = [ROOT / "README.md", ROOT / "README.zh-CN.md", ROOT / "CONTRIBUTING.md",
             ROOT / "CODE_OF_CONDUCT.md", ROOT / "SECURITY.md", ROOT / "CHANGELOG.md"]
    roots.extend((ROOT / "book/src").rglob("*.md"))
    roots.extend((ROOT / "docs").rglob("*.md"))
    roots.extend((ROOT / "evidence").glob("README.md"))
    roots.extend((ROOT / "benchmarks").glob("README.md"))
    return sorted({path for path in roots if path.is_file()})


def check_links(path):
    for match in LINK.finditer(prose(path)):
        url = match[1] or match[2]
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", url):
            continue
        location, _, fragment = url.partition("#")
        destination = (path.parent / unquote(location)).resolve() if location else path
        if not destination.is_relative_to(ROOT) or not destination.exists():
            raise ValueError(f"{path.relative_to(ROOT)}: missing {url}")
        if fragment and destination.suffix == ".md" and unquote(fragment) not in anchors(destination):
            raise ValueError(f"{path.relative_to(ROOT)}: missing anchor {url}")


def main():
    paths = markdown_files()
    for path in paths:
        check_links(path)
    print(f"[book] {len(paths)} Markdown files and their local links passed")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        print(f"[book] {exc}")
        raise SystemExit(1)
