#!/usr/bin/env python3
"""Print lesson references and verify the teaching progression in isolation."""

import argparse
import io
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import tempfile

# Don't leave import caches next to scripts when invoked directly.
sys.dont_write_bytecode = True
from lesson_checks import CHECKS, Lab, archived_paging_check


ROOT = Path(__file__).resolve().parents[1]
SCOPES = ("source", "tests", "benchmarks")
GIT_ENV = {"PATH": os.environ.get("PATH", os.defpath), "LC_ALL": "C",
           "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": "/dev/null"}


def git(where, *args, data=None):
    return subprocess.run(
        ["git", "-C", where, "-c", f"safe.directory={ROOT}", "-c", "core.hooksPath=/dev/null",
         "-c", "commit.gpgSign=false", "-c", "user.name=Course Check",
         "-c", "user.email=check@example.invalid", *args],
        input=data, stdout=subprocess.PIPE, check=True, env=GIT_ENV,
    ).stdout


def load_course():
    rows = json.loads((ROOT / "learn/course.json").read_text(encoding="utf-8"))
    if len(rows) != 19:
        raise ValueError("course.json must contain 19 lessons")
    course = {}
    for number, row in enumerate(rows, 1):
        expected_base = f"{number - 1:02}" if 2 <= number <= 17 else None
        if not re.fullmatch(rf"{number:02}-[a-z0-9-]+", row["unit"]) or row["base"] != expected_base:
            raise ValueError(f"invalid course record for lesson {number:02}")
        if number == 18:
            if row["snapshot"] is not None:
                raise ValueError("the release rehearsal has no kernel snapshot")
        elif not re.fullmatch(r"[0-9a-f]{40}", row["snapshot"]):
            raise ValueError(f"lesson {number:02} needs a full commit ID")
        course[number] = row
    if course[19]["snapshot"] != course[15]["snapshot"]:
        raise ValueError("the architecture lesson must use the disk ELF lesson's load")
    return course


def need_commits(*refs):
    for ref in refs:
        try:
            git(ROOT, "cat-file", "-e", f"{ref}^{{commit}}")
        except subprocess.CalledProcessError as exc:
            raise ValueError(f"missing course commit {ref}; use a complete clone (git fetch --unshallow "
                             "if it is shallow)") from exc


def patch(course, number):
    row = course[number]
    if row["base"] is None:
        raise ValueError("patches are for lessons 02 through 17; see lesson 01 for the skeleton")
    before, after = course[int(row["base"])]["snapshot"], row["snapshot"]
    need_commits(before, after)
    return git(ROOT, "diff", "--no-ext-diff", "--no-textconv", "--binary", "--full-index",
               "--src-prefix=a/", "--dst-prefix=b/", before, after, "--", *SCOPES)


def workspace():
    check_path(ROOT)
    parent = ROOT / "build"
    parent.mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="learn-", dir=parent))
    print(f"[learn] logs and artifacts: {work}", flush=True)
    return work


def check_path(path):
    if any(c.isspace() or c == "," for c in str(path)):
        raise ValueError("use filesystem paths without whitespace or commas for labs and builds")


def verify(course, numbers, tree):
    if tree is None:
        need_commits(*(course[n]["snapshot"] for n in numbers if n != 18))
    work = workspace()
    clone = work / "reference"
    if tree is None and any(n != 18 for n in numbers):
        git(ROOT, "clone", "--quiet", "--shared", "--no-checkout", "--template=", ROOT, clone)
    for number in numbers:
        row = course[number]
        print(f"[learn] {number:02} {row['title']}", flush=True)
        result = work / row["unit"]
        if number == 18:
            lab = Lab(ROOT, result)
            lab.run("release", "bash", ROOT / "scripts/release-practice.sh", result)
        else:
            source = tree if tree is not None else work / f"tree-{number:02}"
            if tree is None:
                git(clone, "worktree", "add", "--quiet", "--detach", source, row["snapshot"])
            lab = Lab(source, result)
            commit = git(source, "rev-parse", "HEAD").decode().strip()
            status = git(source, "status", "--short", "--", *SCOPES).decode()
            (result / "revision.log").write_text(f"revision={commit}\n{status}")
            with archived_paging_check(lab, commit if tree is None else None):
                CHECKS[number](lab)
        print(f"[learn] {number:02} passed", flush=True)
    extra = " (design answers in 19 are self-graded)" if 19 in numbers else ""
    print(f"[learn] {len(numbers)} automatic lesson checks passed{extra}", flush=True)


def stage_entries(output, *, index):
    entries = {}
    for record in output.split(b"\0"):
        if not record:
            continue
        header, filename = record.split(b"\t", 1)
        fields = header.split()
        entries[filename] = (fields[0], fields[1 if index else 2])
    return entries


def check_chain(course):
    """Apply the handout diffs in a genuinely new learner repository."""
    need_commits(*(course[n]["snapshot"] for n in range(1, 18)))
    work = workspace()
    tree = work / "learner"
    tree.mkdir()
    git(tree, "init", "--quiet", "-b", "main", "--template=")
    seed = git(ROOT, "archive", course[1]["snapshot"], ".gitignore", *SCOPES)
    with tarfile.open(fileobj=io.BytesIO(seed)) as archive:
        archive.extractall(tree, filter="data")
    git(tree, "add", ".gitignore", *SCOPES)
    git(tree, "commit", "--quiet", "-m", "Lesson 01: course skeleton")
    git(tree, "switch", "--quiet", "-c", "develop")
    for number in range(1, 18):
        if number > 1:
            diff = patch(course, number)
            (work / f"{number:02}.patch").write_bytes(diff)
            # Preserve historical whitespace: the resulting blobs must match the snapshots.
            git(tree, "apply", "--check", "--index", "--whitespace=nowarn", "-", data=diff)
            git(tree, "apply", "--index", "--whitespace=nowarn", "-", data=diff)
        expected = git(ROOT, "ls-tree", "-rz", course[number]["snapshot"], "--", *SCOPES)
        actual = git(tree, "ls-files", "-sz", "--", *SCOPES)
        if stage_entries(actual, index=True) != stage_entries(expected, index=False):
            raise ValueError(f"lesson {number:02} differs from its reference tree")
        if number > 1:
            git(tree, "commit", "--quiet", "-m", f"Lesson {number:02}: {course[number]['title']}")
        print(f"[learn] {number:02} patch chain matches reference files", flush=True)
    print("[learn] blank-to-17 patch chain passed", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list", help="list lesson paths and snapshot commits")
    commands.add_parser("chain", help="verify all reference patches in a new repository")
    patch_parser = commands.add_parser("patch", help="write a reference patch to stdout")
    patch_parser.add_argument("lesson", type=int, choices=range(2, 18), metavar="02–17")
    check = commands.add_parser("verify", help="run one lesson's checks or the complete course")
    check.add_argument("lesson", nargs="?", type=int, choices=range(1, 20), metavar="01–19")
    check.add_argument("--all", action="store_true")
    check.add_argument("--tree", type=Path, help="check a learner's existing Git working tree")
    args = parser.parse_args()
    try:
        course = load_course()
        if args.command == "list":
            for row in course.values():
                print(f"{row['unit']:<19} {row['snapshot'] or 'local rehearsal':<40}  {row['title']}")
        elif args.command == "patch":
            sys.stdout.buffer.write(patch(course, args.lesson))
        elif args.command == "chain":
            check_chain(course)
        else:
            if args.all == (args.lesson is not None):
                check.error("give one lesson number or --all")
            if args.tree and (args.all or args.lesson == 18):
                check.error("--tree is only for a single source-based lesson")
            tree = args.tree.resolve(strict=True) if args.tree else None
            if tree:
                check_path(tree)
                if not tree.is_dir() or git(tree, "rev-parse", "--show-toplevel").decode().strip() != str(tree):
                    check.error("--tree must name the root of a Git working tree")
            verify(course, list(course) if args.all else [args.lesson], tree)
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        print(f"[learn] {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
