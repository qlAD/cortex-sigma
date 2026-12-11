"""Build the Cortex-Σ static website into site/ (or a caller-supplied directory)."""

from __future__ import annotations

import argparse
from pathlib import Path
import html
import json
import os
import shutil
from typing import TYPE_CHECKING

from tools.book.check_links import ROOT
from tools.course.manifest import load_manifest
from tools.web.summary import Entry, Part, all_entries, load_summary

if TYPE_CHECKING:
    from tools.web.render import Page


WEB = ROOT / "web"
TEMPLATES = WEB / "templates"
ASSETS = WEB / "assets"
SITE = ROOT / "site"
BOOK_TITLE = "Cortex-Σ 从零到一 橙皮书"
GITHUB = "https://github.com/qlAD/cortex-sigma"

# The home page tells the course story in seven parts. The manifest numbers the
# lessons; this table only binds them to the part titles used by the book.
CURRICULUM = (
    ("第零篇", "准备知识", None),
    ("第一篇", "从空仓库到自研启动", range(1, 4)),
    ("第二篇", "接管硬件并进入用户态", range(4, 7)),
    ("第三篇", "进程、线程、调度与同步", range(7, 11)),
    ("第四篇", "磁盘文件、换页与权限", range(11, 15)),
    ("第五篇", "Shell、验收与性能", range(15, 18)),
    ("第六篇", "发布与架构取舍", range(18, 20)),
)


def _apply(template: str, values: dict[str, str]) -> str:
    rendered = template
    for name, value in values.items():
        rendered = rendered.replace("{{" + name + "}}", value)
    if "{{" in rendered:
        raise ValueError("template has an unfilled placeholder")
    return rendered


def _link(from_output: str, to_output: str) -> str:
    relative = os.path.relpath(to_output, Path(from_output).parent)
    return Path(relative).as_posix()


def _assets_for(output: str) -> str:
    current = Path("book") / Path(output).parent
    return Path(os.path.relpath("assets", current)).as_posix()


def _base_for(output: str) -> str:
    relative = Path(os.path.relpath("search-index.json", Path(output).parent))
    parent = relative.parent.as_posix()
    return "" if parent == "." else parent + "/"


def _sidebar(
    home: Entry, parts: tuple[Part, ...], current: Entry
) -> str:
    rows = [
        f'<a class="book-nav-home" href="{_link(current.output, home.output)}">'
        f"{html.escape(home.title)}</a>"
    ]
    for part in parts:
        rows.append('<div class="book-nav-part">')
        if part.title:
            rows.append(f"<p>{html.escape(part.title)}</p>")
        rows.append("<ul>")
        for entry in part.entries:
            active = ' class="is-active" aria-current="page"' if entry == current else ""
            href = _link(current.output, entry.output)
            rows.append(
                f'<li><a{active} href="{href}">{html.escape(entry.title)}</a></li>'
            )
        rows.append("</ul></div>")
    return "\n".join(rows)


def _toc(page: Page) -> str:
    if not page.toc:
        return ""
    rows = ['<nav class="page-toc" aria-label="本页目录"><p>本页</p><ul>']
    for item in page.toc:
        rows.append(
            f'<li class="toc-level-{item.level}">'
            f'<a href="#{item.anchor}">{html.escape(item.title)}</a></li>'
        )
    rows.append("</ul></nav>")
    return "\n".join(rows)


def _chapter_nav(entries: tuple[Entry, ...], current: Entry) -> tuple[str, str]:
    index = entries.index(current)
    previous = entries[index - 1] if index > 0 else None
    following = entries[index + 1] if index + 1 < len(entries) else None

    def render(entry: Entry | None, direction: str, label: str) -> str:
        if entry is None:
            return ""
        href = _link(current.output, entry.output)
        return (
            f'<a class="chapter-{direction}" href="{href}">'
            f'<span>{label}</span><strong>{html.escape(entry.title)}</strong></a>'
        )

    return (
        render(previous, "prev", "上一章"),
        render(following, "next", "下一章"),
    )


def _curriculum(parts: tuple[Part, ...], course: dict[int, dict]) -> str:
    foundations = tuple(
        entry
        for part in parts
        for entry in part.entries
        if entry.href.startswith("foundations/")
    )
    lessons = {
        int(entry.href.split("/", 1)[1][:2]): entry
        for part in parts
        for entry in part.entries
        if entry.href.startswith("lessons/")
    }
    rows = []
    for name, subtitle, numbers in CURRICULUM:
        rows.append('<section class="curriculum-part">')
        rows.append(
            f'<h3><span class="part-name">{html.escape(name)}</span>'
            f"<span class=\"part-subtitle\">{html.escape(subtitle)}</span></h3>"
        )
        rows.append('<div class="chapter-grid">')
        if numbers is None:
            for entry in foundations:
                rows.append(
                    f'<a class="chapter-card" href="book/{entry.output}">'
                    f'<span class="chapter-number">基础</span>'
                    f'<span class="chapter-title">{html.escape(entry.title)}</span></a>'
                )
        else:
            for number in numbers:
                entry = lessons[number]
                rows.append(
                    f'<a class="chapter-card" href="book/{entry.output}'
                    f'#lab-ch{number:02}">'
                    f'<span class="chapter-number">{number:02}</span>'
                    f'<span class="chapter-title">'
                    f'{html.escape(course[number]["title"])}</span></a>'
                )
        rows.append("</div></section>")
    return "\n".join(rows)


def _search_index(pages: dict[Path, tuple[Entry, Page]]) -> str:
    entries = [
        {"title": entry.title, "url": entry.output, "text": page.text}
        for entry, page in pages.values()
    ]
    return json.dumps(entries, ensure_ascii=False, separators=(",", ":"))


def _prepare_output(output: Path) -> Path:
    resolved = output.resolve()
    allowed = ((ROOT / "site").resolve(), (ROOT / "build").resolve())
    if not any(
        resolved == path or resolved.is_relative_to(path) for path in allowed
    ):
        raise ValueError(
            "refusing to replace an output directory outside site/ or build/"
        )
    if resolved.exists():
        shutil.rmtree(resolved)
    resolved.mkdir(parents=True)
    return resolved


def _not_found() -> str:
    return """<!DOCTYPE html>
<html lang="zh-CN" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>页面不存在 · Cortex-Σ</title>
<link rel="icon" href="assets/favicon.svg" type="image/svg+xml">
<link rel="stylesheet" href="assets/site.css">
</head>
<body class="not-found">
<main>
<p class="eyebrow">404</p>
<h1>这个地址没有对应的页面</h1>
<p>可能是链接过期，或者页面在生成时被移动了。</p>
<p><a class="button primary" href="./">回到 Cortex-Σ 首页</a>
<a class="button" href="book/">打开橙皮书</a></p>
</main>
</body>
</html>
"""


def build_site(output: Path = SITE) -> int:
    from tools.web.render import render, verify_heading_ids

    home, parts = load_summary()
    entries = all_entries(home, parts)
    course = load_manifest()

    pages: dict[Path, tuple[Entry, Page]] = {}
    for entry in entries:
        verify_heading_ids(entry.source)
        pages[entry.source] = (entry, render(entry.source))

    target = _prepare_output(output)
    shutil.copytree(ASSETS, target / "assets")

    page_template = (TEMPLATES / "book-page.html").read_text(encoding="utf-8")
    for entry in entries:
        page = pages[entry.source][1]
        previous, following = _chapter_nav(entries, entry)
        rendered = _apply(
            page_template,
            {
                "TITLE": html.escape(page.title),
                "BOOK_TITLE": html.escape(BOOK_TITLE),
                "DESCRIPTION": html.escape(
                    f"{page.title} · Cortex-Σ 橙皮书，从零构建 RISC-V 操作系统。"
                ),
                "ASSETS": _assets_for(entry.output),
                "BASE": _base_for(entry.output),
                "SIDEBAR": _sidebar(home, parts, entry),
                "CONTENT": page.html,
                "TOC": _toc(page),
                "PREV": previous,
                "NEXT": following,
            },
        )
        destination = target / "book" / entry.output
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(rendered, encoding="utf-8")

    (target / "book" / "search-index.json").write_text(
        _search_index(pages), encoding="utf-8"
    )

    index_template = (WEB / "index.html").read_text(encoding="utf-8")
    (target / "index.html").write_text(
        _apply(index_template, {"CURRICULUM": _curriculum(parts, course)}),
        encoding="utf-8",
    )
    (target / "404.html").write_text(_not_found(), encoding="utf-8")
    try:
        shown = target.relative_to(ROOT)
    except ValueError:
        shown = target
    print(
        f"[web] generated {len(entries)} book pages and the home page in {shown}"
    )
    return len(entries)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        type=Path,
        default=SITE,
        help="output directory (default: site/; tests may use build/)",
    )
    args = parser.parse_args()
    build_site(args.output)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except ImportError as exc:
        print(
            "[web] the site builder requires python3-markdown; install it with "
            "`sudo apt install python3-markdown`"
        )
        print(f"[web] {exc}")
        raise SystemExit(1)
    except (OSError, ValueError) as exc:
        print(f"[web] {exc}")
        raise SystemExit(1)
