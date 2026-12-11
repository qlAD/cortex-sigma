"""Parse the Orange Book SUMMARY into site navigation entries."""

from dataclasses import dataclass
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
BOOK = ROOT / "book"
SOURCE = BOOK / "src"
SUMMARY = SOURCE / "SUMMARY.md"

HOME = re.compile(r"^\[([^\]]+)\]\(([^)#]+\.md)\)\s*$")
ENTRY = re.compile(r"^- \[([^\]]+)\]\(([^)#]+\.md)\)\s*$")
PART = re.compile(r"^# (.+?)\s*$")


@dataclass(frozen=True)
class Entry:
    """One chapter (or the book home page) linked from SUMMARY.md."""

    title: str
    source: Path
    href: str

    @property
    def output(self) -> str:
        """Path of the rendered page relative to the site's book directory."""
        if self.href == "README.md":
            return "index.html"
        return Path(self.href).with_suffix(".html").as_posix()


@dataclass(frozen=True)
class Part:
    title: str | None
    entries: tuple[Entry, ...]


def _entry(title: str, target: str) -> Entry:
    source = (SOURCE / target).resolve()
    if not source.is_file() or not source.is_relative_to(SOURCE):
        raise ValueError(f"SUMMARY.md references a missing chapter: {target}")
    return Entry(title=title, source=source, href=target)


def load_summary(path: Path = SUMMARY) -> tuple[Entry, tuple[Part, ...]]:
    home: Entry | None = None
    parts: list[tuple[str | None, list[Entry]]] = []
    current: list[Entry] | None = None

    for line in path.read_text(encoding="utf-8").splitlines():
        match = HOME.match(line)
        if match:
            if home is not None:
                raise ValueError("SUMMARY.md declares more than one home entry")
            home = _entry(*match.groups())
            continue

        match = ENTRY.match(line)
        if match:
            if current is None:
                current = []
                parts.append((None, current))
            current.append(_entry(*match.groups()))
            continue

        match = PART.match(line)
        if match and match.group(1) != "Summary":
            current = []
            parts.append((match.group(1), current))

    if home is None:
        raise ValueError("SUMMARY.md has no book home entry")
    for title, entries in parts:
        if not entries:
            raise ValueError(f"SUMMARY.md has an empty part: {title}")
    return home, tuple(Part(title, tuple(entries)) for title, entries in parts)


def all_entries(home: Entry, parts: tuple[Part, ...]) -> tuple[Entry, ...]:
    return (home,) + tuple(entry for part in parts for entry in part.entries)
