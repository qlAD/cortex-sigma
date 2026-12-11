"""Load and validate the course manifest."""

import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "course/manifest.json"
LESSONS = ROOT / "course/lessons"


def load_manifest():
    rows = json.loads(MANIFEST.read_text(encoding="utf-8"))
    if len(rows) != 19:
        raise ValueError("course/manifest.json must contain 19 lessons")

    course = {}
    for expected, row in enumerate(rows, 1):
        required = {"number", "slug", "path", "title", "checker"}
        allowed = required | {"reuse"}
        if set(row) not in (required, allowed):
            raise ValueError(f"invalid manifest fields for lesson {expected:02}")
        if row["number"] != expected or not re.fullmatch(r"[a-z0-9-]+", row["slug"]):
            raise ValueError(f"invalid identity for lesson {expected:02}")
        if not row["title"] or not re.fullmatch(r"[a-z0-9-]+", row["checker"]):
            raise ValueError(f"invalid metadata for lesson {expected:02}")
        if expected <= 17:
            if row["path"] != f"{expected:02}-{row['slug']}" or "reuse" in row:
                raise ValueError(f"invalid source lesson {expected:02}")
        elif row["path"] is not None:
            raise ValueError(f"lesson {expected:02} must not declare a source path")
        course[expected] = row

    if course[18]["checker"] != "release" or "reuse" in course[18]:
        raise ValueError("lesson 18 must be the source-free release rehearsal")
    if course[19].get("reuse") != 15 or course[19]["checker"] != "architecture":
        raise ValueError("lesson 19 must reuse lesson 15 for architecture analysis")
    return course


def lesson_tree(course, number):
    row = course[number]
    source_number = row.get("reuse", number)
    path = course[source_number]["path"]
    if path is None:
        raise ValueError(f"lesson {number:02} has no source tree")
    tree = LESSONS / path
    if not (tree / "source").is_dir():
        raise ValueError(f"lesson {number:02} is missing its source directory: {tree}")
    return tree
