"""Read chapter trees and produce binary-capable Git patches."""

from dataclasses import dataclass
import os
from pathlib import Path
import shutil
import stat
import subprocess


SCOPES = ("source", "tests", "benchmarks")
GIT_ENV = {
    "PATH": os.environ.get("PATH", os.defpath),
    "LC_ALL": "C",
    "GIT_OPTIONAL_LOCKS": "0",
    "GIT_CONFIG_NOSYSTEM": "1",
    "GIT_CONFIG_GLOBAL": "/dev/null",
}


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
        existing = [scope for scope in SCOPES if (self.root / scope).exists()]
        if existing:
            git(self.root, "-c", "core.fileMode=true", "add", "--force", "--", *existing)
        return self.write_tree()

    def write_tree(self):
        return git(self.root, "write-tree").stdout.strip().decode("ascii")

    def diff(self, before, after):
        return git(self.root, "diff", "--no-ext-diff", "--no-textconv", "--no-renames", "--binary",
                   "--full-index", "--src-prefix=a/", "--dst-prefix=b/", before, after, "--").stdout
