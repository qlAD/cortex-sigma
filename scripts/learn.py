#!/usr/bin/env python3
"""Compare, verify, or maintain the chapter trees shipped with the Orange Book."""

import argparse
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys
import tempfile

# Don't leave import caches next to scripts when invoked directly.
sys.dont_write_bytecode = True
from course_trees import SCOPES, PatchRepo, apply_sync, baseline_files, git, plan_sync, tree_files
from lesson_checks import CHECKS, Lab


ROOT = Path(__file__).resolve().parents[1]
SOURCE_LESSONS = range(1, 18)


def load_course():
    rows = json.loads((ROOT / "learn/course.json").read_text(encoding="utf-8"))
    if len(rows) != 19:
        raise ValueError("course.json must contain 19 lessons")
    for number, row in enumerate(rows, 1):
        keys = {"unit", "title", "reuse"} if number == 19 else {"unit", "title"}
        if (set(row) != keys or not re.fullmatch(rf"{number:02}-[a-z0-9-]+", row["unit"])
                or not row["title"]):
            raise ValueError(f"invalid course record for lesson {number:02}")
    if rows[18]["reuse"] != 15:
        raise ValueError("the architecture lesson must use the disk ELF lesson's workload")
    return dict(enumerate(rows, 1))


def lesson_tree(course, number):
    if number == 18:
        raise ValueError("the release rehearsal has no source tree")
    row = course[number]
    path = ROOT / "learn" / course[row.get("reuse", number)]["unit"]
    if not (path / "source").is_dir():
        raise ValueError(f"lesson {number:02} is missing its source directory: {path}")
    return path


def check_path(path):
    if any(c.isspace() or c == "," for c in str(path)):
        raise ValueError("use filesystem paths without whitespace or commas for labs and builds")


def workspace():
    check_path(ROOT)
    parent = ROOT / "build"
    parent.mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="learn-", dir=parent))
    print(f"[learn] logs and artifacts: {work}", flush=True)
    return work


def verify(course, numbers, tree):
    work = workspace()
    for number in numbers:
        row = course[number]
        print(f"[learn] {number:02} {row['title']}", flush=True)
        result = work / row["unit"]
        if number == 18:
            lab = Lab(ROOT, result)
            lab.run("release", "bash", ROOT / "scripts/release-practice.sh", result)
        else:
            source = tree if tree is not None else lesson_tree(course, number)
            lab = Lab(source, result)
            note = f"source={source}\n"
            repo = git(source, "rev-parse", "--show-toplevel", check=False)
            if repo.returncode == 0:
                top = Path(repo.stdout.decode().strip())
                revision = git(top, "rev-parse", "--verify", "HEAD", check=False)
                if revision.returncode == 0:
                    note += f"revision={revision.stdout.decode().strip()}\n"
                note += git(top, "status", "--short", "--", *(source / s for s in SCOPES)).stdout.decode()
            (result / "revision.log").write_text(note, encoding="utf-8")
            CHECKS[number](lab)
        print(f"[learn] {number:02} passed", flush=True)
    extra = " (design answers in 19 are self-graded)" if 19 in numbers else ""
    print(f"[learn] {len(numbers)} automatic lesson checks passed{extra}", flush=True)


def patch(course, number):
    with tempfile.TemporaryDirectory(prefix="cortex-patch-") as work:
        repo = PatchRepo(Path(work))
        before = repo.stage(tree_files(lesson_tree(course, number - 1)))
        after = repo.stage(tree_files(lesson_tree(course, number)))
        return repo.diff(before, after)


def check_chain(course):
    """Exercise the exported diffs against the 01 skeleton, not against Git history."""
    work = workspace()
    learner = work / "learner"
    learner.mkdir()
    repo = PatchRepo(learner)
    starter = lesson_tree(course, 1)
    (learner / ".gitignore").write_bytes((starter / ".gitignore").read_bytes())
    seed = tree_files(starter)
    trees = [repo.stage(tree_files(lesson_tree(course, number))) for number in SOURCE_LESSONS]
    current = repo.stage(seed)
    for number, expected in enumerate(trees, 1):
        if current != expected:
            diff = repo.diff(current, expected)
            (work / f"{number:02}.patch").write_bytes(diff)
            git(learner, "apply", "--index", "--whitespace=nowarn", "-", data=diff)
            current = repo.write_tree()
        if current != expected:
            raise ValueError(f"lesson {number:02} differs from its reference files")
        print(f"[learn] {number:02} patch chain matches reference files", flush=True)
    print("[learn] blank-to-17 patch chain passed", flush=True)


def propagate(course, args):
    if any(target <= args.lesson for target in args.to):
        raise ValueError("synchronization targets must be later source lessons")
    source = lesson_tree(course, args.lesson)
    before = baseline_files(ROOT, source, args.base)
    after = tree_files(source)
    changes = {name: (before.get(name), after.get(name)) for name in before.keys() | after.keys()
               if before.get(name) != after.get(name)}
    if args.path:
        selected = {}
        for raw in args.path:
            path = PurePosixPath(raw)
            if path.is_absolute() or not path.parts or path.parts[0] not in SCOPES or ".." in path.parts:
                raise ValueError(f"--path must be relative to the chapter and within {', '.join(SCOPES)}")
            matches = {name: change for name, change in changes.items()
                       if path == PurePosixPath(name) or path in PurePosixPath(name).parents}
            if not matches:
                raise ValueError(f"no changes from {args.base} under {path}")
            selected.update(matches)
        changes = selected
    if not changes:
        print(f"[learn] no chapter changes from {args.base}")
        return 0

    blocked = False
    with tempfile.TemporaryDirectory(prefix="cortex-sync-") as work:
        for number in sorted(set(args.to)):
            target = lesson_tree(course, number)
            pending, conflicts = plan_sync(Path(work), target, changes)
            if conflicts:
                blocked = True
                print(f"[learn] {number:02} left unchanged; conflicting paths:")
                for name in conflicts:
                    print(f"  {name}")
            elif pending:
                if args.apply:
                    apply_sync(target, pending)
                print(f"[learn] {number:02} {'updated' if args.apply else 'would update'}:")
                for name in pending:
                    print(f"  {name}")
            else:
                print(f"[learn] {number:02} already matches the selected change")
    if not args.apply:
        print("[learn] preview only; use --apply to update non-conflicting chapters")
    return int(blocked)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list", help="list lesson paths in this checkout")
    commands.add_parser("chain", help="check that the on-demand patches compose from lesson 01")
    patch_parser = commands.add_parser("patch", help="compare one lesson with its predecessor")
    patch_parser.add_argument("lesson", type=int, choices=range(2, 18), metavar="02–17")
    check = commands.add_parser("verify", help="check one lesson or the complete course")
    check.add_argument("lesson", nargs="?", type=int, choices=range(1, 20), metavar="01–19")
    check.add_argument("--all", action="store_true")
    check.add_argument("--tree", type=Path, help="check a learner's own tree containing source/")
    sync = commands.add_parser("propagate", help="preview/apply a chapter fix in selected later lessons")
    sync.add_argument("lesson", type=int, choices=range(1, 17), metavar="SOURCE")
    sync.add_argument("--to", type=int, nargs="+", choices=range(2, 18), required=True, metavar="TARGET")
    sync.add_argument("--base", default="HEAD", help="local Git revision before the fix (default: HEAD)")
    sync.add_argument("--path", action="append", help="limit the fix to this file or directory (repeatable)")
    sync.add_argument("--apply", action="store_true", help="update non-conflicting targets (default: preview)")
    args = parser.parse_args()
    try:
        course = load_course()
        if args.command == "list":
            for number, row in course.items():
                path = (lesson_tree(course, number).relative_to(ROOT) if number != 18
                        else Path("scripts/release-practice.sh"))
                print(f"{row['unit']:<19} {str(path):<30} {row['title']}")
        elif args.command == "patch":
            sys.stdout.buffer.write(patch(course, args.lesson))
        elif args.command == "chain":
            check_chain(course)
        elif args.command == "propagate":
            return propagate(course, args)
        else:
            if args.all == (args.lesson is not None):
                check.error("give one lesson number or --all")
            if args.tree and (args.all or args.lesson == 18):
                check.error("--tree is only for a single source-based lesson")
            tree = args.tree.resolve(strict=True) if args.tree else None
            if tree:
                check_path(tree)
                if not (tree / "source").is_dir():
                    check.error("--tree must name a chapter or learner directory containing source/")
            verify(course, list(course) if args.all else [args.lesson], tree)
    except (ValueError, OSError, subprocess.SubprocessError, TypeError, KeyError) as exc:
        if isinstance(exc, subprocess.CalledProcessError) and exc.stderr:
            print(exc.stderr.decode(errors="replace").strip(), file=sys.stderr)
        print(f"[learn] {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
