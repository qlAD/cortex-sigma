"""Disposable workspaces and process runners for course verification."""

import os
from pathlib import Path
import select
import subprocess
import sys
import tempfile
import time


ROOT = Path(__file__).resolve().parents[2]
SSTC = ("-cpu", "rv64,sstc=true")
ENV = {**os.environ, "LC_ALL": "C", "PYTHONDONTWRITEBYTECODE": "1"}


def check_path(path):
    if any(character.isspace() or character == "," for character in str(path)):
        raise ValueError("use filesystem paths without whitespace or commas for labs and builds")


def create_workspace():
    check_path(ROOT)
    parent = ROOT / "build"
    parent.mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="course-", dir=parent))
    print(f"[course] logs and artifacts: {work}", flush=True)
    return work


class Lab:
    def __init__(self, source: Path, results: Path):
        self.source = source
        self.results = results
        results.mkdir()

    def run(self, name, *command, timeout=120):
        log = self.results / f"{name}.log"
        try:
            with log.open("xb") as output:
                subprocess.run(command, cwd=self.source, env=ENV, check=True, timeout=timeout,
                               stdout=output, stderr=subprocess.STDOUT)
        except subprocess.SubprocessError as exc:
            tail = "\n".join(log.read_text(errors="replace").splitlines()[-15:])
            raise ValueError(f"{name} failed: {exc}\n{tail}\nFull log: {log}") from exc
        return log.read_text(errors="replace")

    def build(self, name, cpus=3, app=False, **flags):
        build = self.results / name
        self.run(f"build-{name}", "make", "-C", "source", f"BUILD={build}", f"CPUS={cpus}",
                 "CROSS_COMPILE=riscv64-linux-gnu-", *(f"{key}={value}" for key, value in flags.items()),
                 "all", *(("shell-app",) if app else ()))
        return build / "kernel.elf"

    def python(self, name, script, *args):
        return self.run(name, sys.executable, "-B", script, *args)

    def qemu(self, name, kernel, end, *, cpus=1, sstc=True, query=None):
        """Stop an idle guest on evidence, never on QEMU's exit code or a fixed sleep."""
        command = ["qemu-system-riscv64", "-machine", "virt", *(SSTC if sstc else ()),
                   "-bios", "none", "-kernel", str(kernel), "-m", "128M", "-smp", str(cpus),
                   "-display", "none", "-monitor", "stdio" if query else "none",
                   "-serial", "none" if query else "stdio"]
        log = self.results / f"{name}.log"
        result = bytearray()
        deadline = time.monotonic() + 20
        with log.open("xb") as output, subprocess.Popen(
            command, env=ENV, stdin=subprocess.PIPE if query else subprocess.DEVNULL,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        ) as guest:
            try:
                while time.monotonic() < deadline:
                    if query:
                        guest.stdin.write(query.encode() + b"\n")
                        guest.stdin.flush()
                    ready, _, _ = select.select([guest.stdout], [], [], 0.1)
                    if ready:
                        chunk = os.read(guest.stdout.fileno(), 4096)
                        if not chunk:
                            break
                        output.write(chunk)
                        result.extend(chunk)
                        if end.encode() in result:
                            return result.decode(errors="replace").replace("\r\n", "\n")
            finally:
                if guest.poll() is None:
                    guest.terminate()
                    try:
                        guest.wait(timeout=3)
                    except subprocess.TimeoutExpired:
                        guest.kill()
                        guest.wait()
        raise ValueError(f"QEMU did not reach {end!r}; see {log}")
