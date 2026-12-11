"""Run U-mode file syscall checks and verify the resulting CortexFS bytes."""

import argparse
from pathlib import Path
import re
import tempfile

from .test_disk import USER_DONE, boot
from .test_filesystem import PRIVATE, write_expected_files
from tests.fixtures.disk_images import (DIRENT, IMAGE_SIZE, INODE, OWNER, SECTOR,
                                        SWAP_START, block_offset)


CREATED = "[abi] created empty roundtrip.bin for the owner"


def verify_boot(qemu, kernel, image, *, first, paging):
    serial = boot(qemu, kernel, image, USER_DONE)
    for marker in ("[fs] mounted existing CortexFS v1",
                   "[thread] exit A status=0x00", "[thread] exit B status=0x00"):
        if marker not in serial:
            raise RuntimeError(f"missing serial marker: {marker}")
    if (CREATED in serial) != first:
        raise RuntimeError("unexpected creation state for roundtrip.bin")
    if paging:
        match = re.search(r"\[paging\] zero=6 in=(\d+)", serial)
        if match is None or int(match[1]) <= 6:
            raise RuntimeError("missing page-ins during user-buffer copies")
        if "[paging] resident=0 slots=0; physical pages returned" not in serial:
            raise RuntimeError("paging resources were not reclaimed")
    elif "[paging]" in serial:
        raise RuntimeError("the pinned-pages kernel should not page")


def verify_image(image, expected, *, paging):
    actual = image.read_bytes()
    if len(actual) != IMAGE_SIZE or actual[:SWAP_START] != expected[:SWAP_START]:
        raise RuntimeError("unexpected bytes in the file region or scratch sector")
    if (actual[SWAP_START:] != expected[SWAP_START:]) != paging:
        raise RuntimeError("unexpected writes or missing writes in the swap region")
    print("[host] owner file contains exactly 32 bytes; private/public inputs and other file sectors unchanged",
          flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernel", type=Path, help="three-hart kernel.elf with file and paging demos")
    parser.add_argument("--pinned-kernel", type=Path, help="also boot a PAGING_DEMO=0 kernel.elf")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="cortex-file-abi-") as directory:
        image = Path(directory) / "disk.img"
        initial = bytearray(IMAGE_SIZE)
        initial[:SECTOR] = b"\x5a" * SECTOR
        initial[SWAP_START - SECTOR:SWAP_START] = b"\xa5" * SECTOR
        initial[SWAP_START:] = b"\x6b" * (IMAGE_SIZE - SWAP_START)
        write_expected_files(initial)
        image.write_bytes(initial)

        print("=== first boot: owner writes via ecall, visitor denied ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, first=True, paging=True)
        expected = bytearray(initial)
        payload = PRIVATE[:32]
        INODE.pack_into(expected, block_offset(1) + 2 * INODE.size, len(payload), OWNER, 131, 0o600)
        DIRENT.pack_into(expected, block_offset(2) + 2 * DIRENT.size, 3, b"roundtrip.bin")
        expected[block_offset(131):block_offset(131) + len(payload)] = payload
        verify_image(image, expected, paging=True)

        print("=== reboot: owner reads the file left on the same image ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, first=False, paging=True)
        verify_image(image, expected, paging=True)

        if args.pinned_kernel is not None:
            image = image.with_name("pinned.img")
            image.write_bytes(initial)
            print("=== paging disabled: check pinned buffers and guard pages ===", flush=True)
            verify_boot(args.qemu, args.pinned_kernel, image, first=True, paging=False)
            verify_image(image, expected, paging=False)
    print("[host] file ABI regression passed")


if __name__ == "__main__":
    main()
