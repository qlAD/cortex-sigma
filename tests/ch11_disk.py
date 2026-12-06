"""Boot the real kernel against disposable images and check the raw disk bytes."""

import argparse
from pathlib import Path
import selectors
import subprocess
import tempfile
import time


SECTOR = 512
PAGE = 4096
IMAGE_SIZE = 8 * 1024 * 1024
SWAP_START = 12288 * SECTOR
USER_DONE = "[thread] shared address space reclaimed"
RETAINED = "[disk] scratch sector retained from a previous boot"


def boot(qemu, kernel, image, stop_at, *, cpu="rv64,sstc=true"):
    cmd = [qemu, "-machine", "virt", "-cpu", cpu, "-bios", "none",
           "-kernel", str(kernel), "-m", "128M", "-smp", "3", "-nographic"]
    if image is not None:
        cmd += ["-global", "virtio-mmio.force-legacy=false",
                "-drive", f"if=none,id=disk,format=raw,cache=writethrough,file={image}",
                "-device", "virtio-blk-device,drive=disk"]
    output = bytearray()
    deadline = time.monotonic() + 15
    with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, bufsize=0) as vm:
        try:
            with selectors.DefaultSelector() as events:
                events.register(vm.stdout, selectors.EVENT_READ)
                while b"\n" not in output.partition(stop_at.encode())[2]:
                    if not events.select(max(0, deadline - time.monotonic())):
                        raise RuntimeError(f"QEMU timed out waiting for {stop_at!r}")
                    chunk = vm.stdout.read(4096)
                    if not chunk:
                        raise RuntimeError(f"QEMU exited before {stop_at!r}")
                    output.extend(chunk)
            rest, _ = vm.communicate(b"\x01x", timeout=5)  # Ctrl+A, X
            output.extend(rest)
            if vm.returncode != 0:
                raise RuntimeError(f"QEMU exited with status {vm.returncode}")
        finally:
            if vm.poll() is None:
                vm.kill()
                vm.wait()
            print(output.decode(errors="replace").replace("\r", "").rstrip(), flush=True)
    return output.decode(errors="replace")


def verify_boot(qemu, kernel, image, scratch):
    serial = boot(qemu, kernel, image, USER_DONE)
    for marker in (scratch, "[swap] first and last slots passed 4 KiB read/write",
                   "[disk] out-of-range sectors and swap slots rejected",
                   "[sync] atomic and spinlock counters match",
                   "[thread] exit A status=0x00", "[thread] exit B status=0x00"):
        if marker not in serial:
            raise RuntimeError(f"missing serial marker: {marker}")


def pattern(size, seed):
    return bytes((seed + i + (i >> 8)) & 0xff for i in range(size))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernel", type=Path, help="three-hart kernel.elf")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="cortex-ch11-") as directory:
        image = Path(directory) / "disk.img"
        expected = bytearray(IMAGE_SIZE)
        expected[SECTOR:2 * SECTOR] = b"\x5a" * SECTOR
        expected[SWAP_START - SECTOR:SWAP_START] = b"\xa5" * SECTOR
        image.write_bytes(expected)

        print("=== first boot: 8 MiB ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, "[disk] scratch sector written and read back")
        expected[:SECTOR] = pattern(SECTOR, 0x53)
        expected[SWAP_START:SWAP_START + PAGE] = pattern(PAGE, 0x13)
        expected[-PAGE:] = pattern(PAGE, 0xa7)
        if image.read_bytes() != expected:
            raise RuntimeError("raw image differs from the expected sector layout")
        print("[host] scratch and both swap pages match; all other sectors unchanged", flush=True)

        print("=== reboot: same image ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, RETAINED)
        if image.read_bytes() != expected:
            raise RuntimeError("disk contents changed unexpectedly on reboot")

        print("=== oversized image: slot 512 still out of range ===", flush=True)
        guard = b"\x6b" * PAGE
        with image.open("ab") as disk:
            disk.write(guard)
        verify_boot(args.qemu, args.kernel, image, RETAINED)
        if image.read_bytes() != expected + guard:
            raise RuntimeError("I/O wrote past the swap region")

        print("=== undersized image: rejected without writes ===", flush=True)
        small = bytes(1024 * 1024)
        image = image.with_name("small.img")
        image.write_bytes(small)
        boot(args.qemu, args.kernel, image, '"disk image too small (need at least 8 MiB)"')
        if image.read_bytes() != small:
            raise RuntimeError("undersized image was modified")

        print("=== no image: device discovery fails clearly ===", flush=True)
        boot(args.qemu, args.kernel, None, '"virtio-blk device not found"')
    print("[host] ch11 disk regression passed")


if __name__ == "__main__":
    main()
