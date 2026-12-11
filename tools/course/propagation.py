"""Selectively propagate a chapter fix into later reference trees."""

import io
from pathlib import Path
import stat
import tarfile
import tempfile

from .patches import File, SCOPES, git, ignored, tree_files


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
            if len(parts) < 2 or parts[0] not in SCOPES or any(ignored(part) for part in parts):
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
        if current is None and (path.exists() or any(parent.is_file() for parent in path.parents if parent != root)):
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
            temporary = Path(handle.name)
        try:
            temporary.write_bytes(new.data)
            temporary.chmod(mode)
            temporary.replace(path)
        finally:
            temporary.unlink(missing_ok=True)
