"""Render Orange Book Markdown into HTML for the static site."""

from dataclasses import dataclass
from html.parser import HTMLParser
from pathlib import Path
import os
import re

import markdown
from markdown.extensions import Extension
from markdown.treeprocessors import Treeprocessor

from tools.book.check_links import ROOT, anchors, prose
from tools.web.summary import SOURCE


LINK = re.compile(r"\[([^\]\n]+)\]\((?:<([^>\n]+)>|([^\s)\n]+))\)")
HEADING = re.compile(r"^(#{1,6}) (.+)$", re.MULTILINE)
EXPLICIT_ID = re.compile(r'<a\s+id="([^"]+)"')
SLUG = re.compile(r"[^\w\- ]")
EXTERNAL = re.compile(r'<a href="(https?://[^"]+)"')
TITLE_MARKUP = re.compile(r"[`*_~]|\[([^\]]+)\]\([^)]*\)")

GITHUB = "https://github.com/qlAD/cortex-sigma"
DEFAULT_BRANCH = "main"
SEARCH_TEXT_LIMIT = 1500


@dataclass(frozen=True)
class TocItem:
    level: int
    title: str
    anchor: str


@dataclass(frozen=True)
class Page:
    title: str
    html: str
    toc: tuple[TocItem, ...]
    text: str


def slugify(title: str) -> str:
    """Match tools/book/check_links.py so every internal anchor keeps working."""
    return SLUG.sub("", title.lower()).replace(" ", "-")


def heading_ids(path: Path) -> list[str]:
    """Pre-compute heading ids in document order, matching check_links.anchors()."""
    text = prose(path)
    found = set(EXPLICIT_ID.findall(text))
    ids: list[str] = []
    for _, title in HEADING.findall(text):
        slug = slugify(title)
        candidate = slug
        index = 1
        while candidate in found:
            candidate = f"{slug}-{index}"
            index += 1
        found.add(candidate)
        ids.append(candidate)
    return ids


def _headings(path: Path) -> list[tuple[int, str]]:
    return [(len(hashes), title) for hashes, title in HEADING.findall(prose(path))]


def _plain_title(title: str) -> str:
    return TITLE_MARKUP.sub(lambda match: match.group(1) or "", title).strip()


def _page_title(path: Path) -> str:
    headings = _headings(path)
    if not headings:
        raise ValueError(f"book source has no headings: {path.relative_to(ROOT)}")
    if path.name == "README.md":
        return _plain_title(headings[0][1])
    for level, title in headings:
        if level == 2:
            return _plain_title(title)
    return _plain_title(headings[0][1])


def _toc(path: Path, ids: list[str]) -> tuple[TocItem, ...]:
    items = []
    for (level, title), anchor in zip(_headings(path), ids):
        if 2 <= level <= 3:
            items.append(TocItem(level=level, title=_plain_title(title), anchor=anchor))
    return tuple(items)


def rewrite_links(text: str, source: Path) -> str:
    """Point book links at their HTML twins and repository links at GitHub."""

    def replace(match: re.Match[str]) -> str:
        label, angle, plain = match.groups()
        url = angle or plain
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", url):
            return match.group(0)

        location, separator, fragment = url.partition("#")
        if not location:
            return f"[{label}](#{fragment})"

        target = (source.parent / location).resolve()
        if not target.is_relative_to(ROOT) or not target.exists():
            raise ValueError(
                f"{source.relative_to(ROOT)}: missing link target {url}"
            )

        if target.is_relative_to(SOURCE) and target.suffix == ".md":
            relative = target.relative_to(SOURCE).with_suffix(".html")
            if relative == Path("README.html"):
                relative = Path("index.html")
            start = source.parent.relative_to(SOURCE)
            href = Path(os.path.relpath(relative, start)).as_posix()
        else:
            kind = "tree" if target.is_dir() else "blob"
            relative = target.relative_to(ROOT).as_posix()
            href = f"{GITHUB}/{kind}/{DEFAULT_BRANCH}/{relative}"

        rendered = href + (f"#{fragment}" if separator else "")
        return f"[{label}]({rendered})" if " " not in rendered else f"[{label}](<{rendered}>)"

    return LINK.sub(replace, text)


class _HeadingIdProcessor(Treeprocessor):
    """Assign the pre-computed ids to rendered headings in document order."""

    def __init__(self, md: markdown.Markdown, ids: list[str]):
        super().__init__(md)
        self._ids = list(ids)

    def run(self, root):
        wanted = {"h1", "h2", "h3", "h4", "h5", "h6"}
        for element in root.iter():
            if element.tag not in wanted:
                continue
            if not self._ids:
                raise ValueError("rendered page has more headings than its source")
            element.set("id", self._ids.pop(0))
        if self._ids:
            raise ValueError("rendered page has fewer headings than its source")


class _HeadingIdsExtension(Extension):
    def __init__(self, ids: list[str]):
        super().__init__()
        self._ids = ids

    def extendMarkdown(self, md: markdown.Markdown):
        md.treeprocessors.register(
            _HeadingIdProcessor(md, self._ids), "book_heading_ids", 0
        )


class _TextExtractor(HTMLParser):
    SKIP = {"script", "style"}

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self._chunks: list[str] = []
        self._skip_depth = 0

    def handle_starttag(self, tag, attrs):
        if tag in self.SKIP:
            self._skip_depth += 1

    def handle_endtag(self, tag):
        if tag in self.SKIP and self._skip_depth:
            self._skip_depth -= 1

    def handle_data(self, data):
        if not self._skip_depth:
            self._chunks.append(data)

    def text(self) -> str:
        return re.sub(r"\s+", " ", "".join(self._chunks)).strip()


def plain_text(html: str) -> str:
    parser = _TextExtractor()
    parser.feed(html)
    parser.close()
    return parser.text()


def render(source: Path) -> Page:
    if not source.is_relative_to(SOURCE):
        raise ValueError(f"refusing to render a source outside book/src: {source}")
    ids = heading_ids(source)
    text = source.read_text(encoding="utf-8")
    text = text.replace("<details>", '<details markdown="1">')
    text = rewrite_links(text, source)

    body = markdown.Markdown(
        extensions=["extra", "sane_lists", _HeadingIdsExtension(ids)],
        output_format="html5",
    ).convert(text)
    body = EXTERNAL.sub(
        r'<a href="\1" target="_blank" rel="noopener noreferrer"', body
    )
    return Page(
        title=_page_title(source),
        html=body,
        toc=_toc(source, ids),
        text=plain_text(body)[:SEARCH_TEXT_LIMIT],
    )


def verify_heading_ids(source: Path) -> None:
    """Guard that the generated ids cover every anchor the book relies on."""
    expected = anchors(source)
    generated = set(heading_ids(source)) | set(EXPLICIT_ID.findall(prose(source)))
    if generated != expected:
        missing = expected - generated
        extra = generated - expected
        raise ValueError(
            f"{source.relative_to(ROOT)}: heading ids differ from check_links "
            f"(missing={sorted(missing)}, extra={sorted(extra)})"
        )
