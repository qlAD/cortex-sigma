#!/usr/bin/env python3
"""Preview or remove disposable build directories created by project entry points."""

import argparse
from pathlib import Path
import re
import shutil
import sys


ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build"
PATTERNS = {
    "course": re.compile(r"course-[a-z0-9_]{8}"),
    "quickstart": re.compile(r"quickstart-[A-Za-z0-9]{6}"),
    "integration": re.compile(r"system-[A-Za-z0-9]{6}"),
    "current": re.compile(r"check-current-[A-Za-z0-9]{6}"),
}


def candidates(kinds):
    """Return recognized, direct children of build/ without following links."""
    if not BUILD.is_dir():
        return []
    found = []
    for path in BUILD.iterdir():
        if path.is_symlink() or not path.is_dir():
            continue
        for kind in kinds:
            if PATTERNS[kind].fullmatch(path.name):
                found.append((kind, path))
                break
    return sorted(found, key=lambda item: item[1].name)


def disk_usage(path):
    """Measure allocated bytes so sparse fixture disks do not inflate the preview."""
    total = path.stat().st_blocks * 512
    for item in path.rglob("*"):
        total += item.lstat().st_blocks * 512
    return total


def human_size(size):
    value = float(size)
    for unit in ("B", "KiB", "MiB", "GiB"):
        if value < 1024 or unit == "GiB":
            return f"{value:.0f} {unit}" if unit == "B" else f"{value:.1f} {unit}"
        value /= 1024
    raise AssertionError("unreachable")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--kind", action="append", choices=PATTERNS, dest="kinds",
        help="limit cleanup to one artifact kind (repeatable; default: all)",
    )
    parser.add_argument(
        "--apply", action="store_true",
        help="remove the listed directories (default: preview only)",
    )
    args = parser.parse_args()
    selected = candidates(args.kinds or PATTERNS)
    if not selected:
        print("[clean] no generated build directories matched")
        return 0

    sizes = [(kind, path, disk_usage(path)) for kind, path in selected]
    action = "removing" if args.apply else "would remove"
    print(f"[clean] {action} {len(sizes)} directories ({human_size(sum(s for _, _, s in sizes))}):")
    for kind, path, size in sizes:
        print(f"  {kind:<11} {path.relative_to(ROOT)} ({human_size(size)})")

    if not args.apply:
        print("[clean] preview only; rerun with --apply to remove exactly these directories")
        return 0

    for _, path, _ in sizes:
        # candidates() already enforces this boundary; repeat it immediately before deletion.
        if path.parent != BUILD or path.is_symlink() or not any(
            pattern.fullmatch(path.name) for pattern in PATTERNS.values()
        ):
            raise ValueError(f"refusing to remove unexpected path: {path}")
        shutil.rmtree(path)
    print("[clean] generated build directories removed")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as exc:
        print(f"[clean] {exc}", file=sys.stderr)
        sys.exit(1)
