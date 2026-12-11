"""Check real user paging, its on-disk sectors, and rejected faults under QEMU."""

import argparse
from pathlib import Path
import re
import struct
import tempfile
import time

from .test_disk import USER_DONE, boot
from .test_filesystem import write_expected_files
from tests.fixtures.disk_images import IMAGE_SIZE, PAGE, SECTOR, SWAP_START


STATS = re.compile(r"\[paging\] zero=(\d+) in=(\d+) out=(\d+) peak=(\d+) "
                   r"second-chance=(\d+) access-faults=(\d+)")


def verify_paging(qemu, kernel, image, initial, *, svade=False, budget=3):
    cpu = "rv64,sstc=true" + (",svade=true,svadu=false" if svade else "")
    image.write_bytes(initial)
    started = time.perf_counter_ns()
    serial = boot(qemu, kernel, image, USER_DONE, cpu=cpu)
    elapsed_ns = time.perf_counter_ns() - started
    for marker in ("[fs] mounted existing CortexFS v1",
                   "[paging] user data verified",
                   "[paging] resident=0 slots=0; physical pages returned",
                   "[thread] exit A status=0x00", "[thread] exit B status=0x00"):
        if marker not in serial:
            raise RuntimeError(f"missing serial marker: {marker}")
    counts = STATS.search(serial)
    if counts is None:
        raise RuntimeError("missing paging counters")
    zero, swap_in, swap_out, peak, chances, access_faults = map(int, counts.groups())
    evicted = 6 - budget
    if (zero != 6 or peak != budget or swap_in < evicted or
            swap_out - swap_in != evicted or chances <= 3 or
            (svade and access_faults == 0)):
        raise RuntimeError(f"unexpected paging counters: {counts.group()}")

    actual = image.read_bytes()
    if len(actual) != IMAGE_SIZE or actual[:SWAP_START] != initial[:SWAP_START]:
        raise RuntimeError("paging touched bytes outside the swap region")
    page_words = PAGE // 8
    patterns = {struct.pack(f"<{page_words}Q", *((tag << 32) | word
                                               for word in range(1, page_words + 1)))
                for tag in range(1, 7)}
    changed = 0
    for start in range(SWAP_START, IMAGE_SIZE, PAGE):
        block = actual[start:start + PAGE]
        if block != initial[start:start + PAGE]:
            if block not in patterns:
                raise RuntimeError(f"invalid page at swap slot {(start - SWAP_START) // PAGE}")
            changed += 1
    if not evicted <= changed <= swap_out:
        raise RuntimeError(f"unexpected number of written swap slots: {changed}")
    print(f"[host] {changed} swap slots contain exact user pages; file region and scratch unchanged",
          flush=True)
    return {
        "elapsed_ns": elapsed_ns,
        "zero": zero,
        "swap_in": swap_in,
        "swap_out": swap_out,
        "peak": peak,
        "second_chance": chances,
        "access_faults": access_faults,
        "changed_slots": changed,
    }


def verify_rejection(qemu, kernel, image, initial, cause, addr):
    image.write_bytes(initial)
    serial = boot(qemu, kernel, image, "[panic] assertion failed: unexpected S-mode trap")
    for marker in (f"[trap] scause=0x{cause:016x}", f"[trap] stval=0x{addr:016x}"):
        if marker not in serial:
            raise RuntimeError(f"missing rejected fault marker: {marker}")
    if image.read_bytes() != initial:
        raise RuntimeError("rejected fault changed the raw image")
    print("[host] rejected fault left the image unchanged", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernel", type=Path, help="three-hart kernel.elf with paging enabled")
    parser.add_argument("guard_kernel", type=Path, help="PAGING_FAULT_TEST=1 kernel.elf")
    parser.add_argument("nx_kernel", type=Path, help="PAGING_FAULT_TEST=2 kernel.elf")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    parser.add_argument("--svade", action="store_true", help="also test software A-bit faults")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="cortex-paging-") as directory:
        image = Path(directory) / "disk.img"
        initial = bytearray(IMAGE_SIZE)
        initial[:SECTOR] = b"\x5a" * SECTOR
        initial[SWAP_START:] = b"\xa5" * (IMAGE_SIZE - SWAP_START)
        write_expected_files(initial)

        print("=== demand zero, clock eviction and swap-in ===", flush=True)
        verify_paging(args.qemu, args.kernel, image, initial)
        if args.svade:
            print("=== Svade: software handles a resident A-bit fault ===", flush=True)
            verify_paging(args.qemu, args.kernel, image, initial, svade=True)
        print("=== load just beyond the anonymous window ===", flush=True)
        verify_rejection(args.qemu, args.guard_kernel, image, initial, 13, 0x20016000)
        print("=== instruction fetch from a resident anonymous page ===", flush=True)
        verify_rejection(args.qemu, args.nx_kernel, image, initial, 12, 0x20010000)
    print("[host] paging regression passed")


if __name__ == "__main__":
    main()
