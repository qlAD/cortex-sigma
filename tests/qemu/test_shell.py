"""Build a dedicated CortexFS image or run the Shell regression in QEMU."""

import argparse
import os
from pathlib import Path
import select
import subprocess
import tempfile
import time

from tests.fixtures.disk_images import (DIRENT, FS_END, FS_FIRST, IMAGE_SIZE, INODE,
                                        OWNER, SECTOR, SUPER, block_offset)


def image_bytes(app):
    payload = app.read_bytes()
    if not 0 < len(payload) <= 32 * 1024:
        raise ValueError("disk-app.elf must fit in one CortexFS file")

    image = bytearray(IMAGE_SIZE)
    SUPER.pack_into(image, block_offset(0), b"CORTEXFS", 1, SECTOR,
                    FS_END - FS_FIRST, 1, 2, 3, 16, 64)
    records = (
        (b"readme.txt", 0o644, b"file from CortexFS\n"),
        (b"hello.elf", 0o644, payload),
        (b"bad.elf", 0o644, b"not an ELF\n"),
        (b"private.txt", 0o600, b"owner-only text\n"),
    )
    for slot, (name, mode, data) in enumerate(records):
        block = 3 + slot * 64
        INODE.pack_into(image, block_offset(1) + slot * INODE.size,
                        len(data), OWNER, block, mode)
        DIRENT.pack_into(image, block_offset(2) + slot * DIRENT.size, slot + 1, name)
        image[block_offset(block):block_offset(block) + len(data)] = data
    return image


def read_until(proc, marker):
    result = bytearray()
    deadline = time.monotonic() + 10
    while marker not in result and time.monotonic() < deadline:
        ready, _, _ = select.select([proc.stdout], [], [], 0.1)
        if ready:
            chunk = os.read(proc.stdout.fileno(), 4096)
            if not chunk:
                break
            result.extend(chunk)
    text = result.decode(errors="replace").replace("\r\n", "\n")
    print(text, end="", flush=True)
    if marker not in result:
        raise RuntimeError(f"serial output did not contain {marker!r}")
    return text


def verify(qemu, kernel, image, expected):
    command = [
        qemu, "-machine", "virt", "-cpu", "rv64,sstc=true", "-bios", "none",
        "-kernel", str(kernel), "-m", "128M", "-smp", "3",
        "-display", "none", "-monitor", "none", "-serial", "stdio",
        "-global", "virtio-mmio.force-legacy=false",
        "-drive", f"if=none,id=disk,format=raw,cache=writethrough,file={image}",
        "-device", "virtio-blk-device,drive=disk",
    ]
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as proc:
        try:
            if "[shell] CortexFS ready" not in read_until(proc, b"cortex> "):
                raise RuntimeError("Shell mode did not start")
            steps = (
                (b"help", ("cat NAME | run NAME",)),
                (b"ls", ("\nreadme.txt\nhello.elf\nbad.elf\nprivate.txt\n",)),
                (b"cat readme.txt", ("\nfile from CortexFS\n",)),
                (b"cat private.txt", ("\npermission denied\n",)),
                (b"run private.txt", ("\npermission denied\n",)),
                (b"run bad.elf", ("\ninvalid ELF\n",)),
                (b"run missing.elf", ("\nfile not found\n",)),
                (b"run hello.elf", ("[shell] loaded from disk: hello.elf",
                                    "[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"run hello.elf", ("[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"quit", ("[shell] stopped",)),
            )
            for request, markers in steps:
                for byte in request + b"\r":
                    proc.stdin.write(bytes([byte]))
                    proc.stdin.flush()
                    time.sleep(0.003)
                end = b"[shell] stopped" if request == b"quit" else b"cortex> "
                reply = read_until(proc, end)
                if not all(marker in reply for marker in markers):
                    raise RuntimeError(f"unexpected response to {request!r}")
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()
    if image.read_bytes() != expected:
        raise RuntimeError("read-only Shell commands changed the image")
    print("\n[host] Shell and disk ELF regression passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--image", type=Path, help="create an interactive image without overwriting")
    mode.add_argument("--kernel", type=Path, help="run the regression on a temporary image")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    payload = image_bytes(args.app)
    if args.image:
        with args.image.open("xb") as image:
            image.write(payload)
    else:
        with tempfile.TemporaryDirectory(prefix="cortex-shell-") as folder:
            image = Path(folder) / "disk.img"
            image.write_bytes(payload)
            verify(args.qemu, args.kernel.resolve(), image, payload)


if __name__ == "__main__":
    main()
