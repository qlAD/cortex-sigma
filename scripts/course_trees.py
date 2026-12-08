"""Read, compare, and selectively update chapter trees without a course Git history."""

from dataclasses import dataclass
import io
import os
from pathlib import Path
import shutil
import stat
import subprocess
import tarfile
import tempfile


SCOPES = ("source", "tests", "benchmarks")
GIT_ENV = {"PATH": os.environ.get("PATH", os.defpath), "LC_ALL": "C", "GIT_OPTIONAL_LOCKS": "0",
           "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": "/dev/null"}


def git(where, *args, data=None, check=True):
    return subprocess.run(
        ["git", "-C", where, "-c", f"safe.directory={where}", "-c", "core.hooksPath=/dev/null",
         *args], input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=GIT_ENV, check=check,
    )


@dataclass(frozen=True)
class File:
    data: bytes
    executable: bool = False


def ignored(name):
    return (name in {".git", "__pycache__", ".DS_Store", "Thumbs.db"} or name.startswith("~$")
            or name.endswith((".o", ".d", ".swp", ".pyc")))


def tree_files(root):
    """Collect regular, non-artifact files in the three public patch scopes."""
    if root.is_symlink():
        raise ValueError(f"chapter directory is a symlink: {root}")
    result = {}

    def visit(path):
        if ignored(path.name):
            return
        mode = path.lstat().st_mode
        if stat.S_ISDIR(mode):
            for child in sorted(path.iterdir()):
                visit(child)
        elif stat.S_ISREG(mode):
            result[path.relative_to(root).as_posix()] = File(path.read_bytes(), bool(mode & stat.S_IXUSR))
        else:
            raise ValueError(f"expected a regular chapter file: {path}")

    for scope in SCOPES:
        path = root / scope
        if path.exists() or path.is_symlink():
            if not path.is_dir() or path.is_symlink():
                raise ValueError(f"expected a chapter directory: {path}")
            visit(path)
    return result


class PatchRepo:
    """Produce ordinary binary-capable Git patches in a disposable repository."""

    def __init__(self, root):
        self.root = root
        git(root, "init", "--quiet", "--template=")

    def stage(self, files):
        git(self.root, "read-tree", "--empty")
        for scope in SCOPES:
            path = self.root / scope
            if path.is_dir():
                shutil.rmtree(path)
        for name, file in files.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(file.data)
            path.chmod(0o755 if file.executable else 0o644)
        existing = [s for s in SCOPES if (self.root / s).exists()]
        if existing:
            git(self.root, "-c", "core.fileMode=true", "add", "--force", "--", *existing)
        return self.write_tree()

    def write_tree(self):
        return git(self.root, "write-tree").stdout.strip().decode("ascii")

    def diff(self, before, after):
        return git(self.root, "diff", "--no-ext-diff", "--no-textconv", "--no-renames", "--binary",
                   "--full-index", "--src-prefix=a/", "--dst-prefix=b/", before, after, "--").stdout


def baseline_files(repo, unit_path, revision):
    ref = git(repo, "rev-parse", "--verify", "--end-of-options", f"{revision}^{{commit}}", check=False)
    if ref.returncode:
        raise ValueError(f"invalid Git baseline: {revision}; commit the chapter baseline first")
    commit = ref.stdout.strip().decode("ascii")
    path = unit_path.relative_to(repo).as_posix()
    archive = git(repo, "archive", "--format=tar", f"{commit}:{path}", check=False)
    if archive.returncode:
        raise ValueError(f"{path} is missing from {revision}; choose a baseline containing this chapter")
    result = {}
    with tarfile.open(fileobj=io.BytesIO(archive.stdout)) as tar:
        for member in tar:
            parts = Path(member.name).parts
            if len(parts) < 2 or parts[0] not in SCOPES or any(ignored(p) for p in parts):
                continue
            if member.isdir():
                continue
            if not member.isfile():
                raise ValueError(f"unsupported baseline file: {member.name}")
            with tar.extractfile(member) as file:
                result[member.name] = File(file.read(), bool(member.mode & stat.S_IXUSR))
    return result


def merge_change(scratch, old, new, target):
    """Return (safe, result); conflicts never leave markers in a target tree."""
    if target == old or target == new:
        return True, new
    if old is None or new is None or target is None:
        return False, None

    executable = new.executable if target.executable == old.executable else target.executable
    if target.data == old.data or target.data == new.data:
        return True, File(new.data, executable)
    if old.data == new.data:
        return True, File(target.data, executable)
    if any(b"\0" in file.data for file in (old, new, target)):
        return False, None

    for name, file in (("target", target), ("old", old), ("new", new)):
        (scratch / name).write_bytes(file.data)
    merged = git(scratch, "merge-file", "-p", "target", "old", "new", check=False)
    if merged.returncode:
        return False, None
    return True, File(merged.stdout, executable)


def plan_sync(scratch, root, changes):
    target = tree_files(root)
    pending, conflicts = {}, []
    for name, (old, new) in sorted(changes.items()):
        current = target.get(name)
        path = root / name
        if current is None and (path.exists() or any(p.is_file() for p in path.parents if p != root)):
            conflicts.append(name)
            continue
        clean, merged = merge_change(scratch, old, new, current)
        if not clean:
            conflicts.append(name)
        elif current != merged:
            pending[name] = (current, merged)
    return pending, conflicts


def apply_sync(root, pending):
    current = tree_files(root)
    if any(current.get(name) != old for name, (old, _) in pending.items()):
        raise ValueError(f"target changed during synchronization: {root}; preview again")
    for name, (old, new) in pending.items():
        path = root / name
        if new is None:
            path.unlink()
            continue
        mode = stat.S_IMODE(path.stat().st_mode) if old else 0o644
        mode = (mode | stat.S_IXUSR) if new.executable else (mode & ~0o111)
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as handle:
            temp = Path(handle.name)
        try:
            temp.write_bytes(new.data)
            temp.chmod(mode)
            temp.replace(path)
        finally:
            temp.unlink(missing_ok=True)
