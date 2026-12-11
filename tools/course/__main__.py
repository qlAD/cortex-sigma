#!/usr/bin/env python3
"""Compare, verify, or maintain the chapter trees shipped with the Orange Book."""

import argparse
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tempfile

from .lesson_checks import CHECKS
from .manifest import ROOT, lesson_tree, load_manifest
from .patches import PatchRepo, SCOPES, git, tree_files
from .propagation import apply_sync, baseline_files, plan_sync
from .workspace import Lab, check_path, create_workspace


SOURCE_LESSONS = range(1, 18)


def verify(course, numbers, tree):
    work = create_workspace()
    for number in numbers:
        row = course[number]
        print(f"[course] {number:02} {row['title']}", flush=True)
        result = work / (row["path"] or f"{number:02}-{row['slug']}")
        if row["checker"] == "release":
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
                note += git(top, "status", "--short", "--", *(source / scope for scope in SCOPES)).stdout.decode()
            (result / "revision.log").write_text(note, encoding="utf-8")
            CHECKS[row["checker"]](lab)
        print(f"[course] {number:02} passed", flush=True)
    extra = " (design answers in 19 are self-graded)" if 19 in numbers else ""
    print(f"[course] {len(numbers)} automatic lesson checks passed{extra}", flush=True)


def patch(course, number):
    with tempfile.TemporaryDirectory(prefix="cortex-patch-") as work:
        repo = PatchRepo(Path(work))
        before = repo.stage(tree_files(lesson_tree(course, number - 1)))
        after = repo.stage(tree_files(lesson_tree(course, number)))
        return repo.diff(before, after)


def check_chain(course):
    """Exercise the exported diffs against the 01 skeleton, not against Git history."""
    work = create_workspace()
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
        print(f"[course] {number:02} patch chain matches reference files", flush=True)
    print("[course] blank-to-17 patch chain passed", flush=True)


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
        print(f"[course] no chapter changes from {args.base}")
        return 0

    blocked = False
    with tempfile.TemporaryDirectory(prefix="cortex-sync-") as work:
        for number in sorted(set(args.to)):
            target = lesson_tree(course, number)
            pending, conflicts = plan_sync(Path(work), target, changes)
            if conflicts:
                blocked = True
                print(f"[course] {number:02} left unchanged; conflicting paths:")
                for name in conflicts:
                    print(f"  {name}")
            elif pending:
                if args.apply:
                    apply_sync(target, pending)
                print(f"[course] {number:02} {'updated' if args.apply else 'would update'}:")
                for name in pending:
                    print(f"  {name}")
            else:
                print(f"[course] {number:02} already matches the selected change")
    if not args.apply:
        print("[course] preview only; use --apply to update non-conflicting chapters")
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
        course = load_manifest()
        if args.command == "list":
            for number, row in course.items():
                path = (lesson_tree(course, number).relative_to(ROOT) if row["checker"] != "release"
                        else Path("scripts/release-practice.sh"))
                print(f"{number:02}-{row['slug']:<16} {str(path):<42} {row['title']}")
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
        print(f"[course] {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
