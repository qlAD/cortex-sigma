"""Verify CortexFS v1 on a real QEMU boot, a reboot, and malformed images."""

import argparse
from pathlib import Path
import struct
import tempfile

from ch11_disk import USER_DONE, boot


SECTOR = 512
FS_FIRST = 1
FS_END = 12288
IMAGE_SIZE = 8 * 1024 * 1024
SUPER = struct.Struct("<8s8I472x")
INODE = struct.Struct("<IIIH18x")
DIRENT = struct.Struct("<I28s")
OWNER = 1000
PRIVATE = bytes((0x3c + 17 * i + (i >> 9)) & 0xff for i in range(1317))
PUBLIC = b"Cortex-Sigma public file\n"
FORMATTED = "[fs] formatted blank CortexFS v1"
MOUNTED = "[fs] mounted existing CortexFS v1"
CREATED = ("[fs] created notes.bin", "[fs] created public.txt")
CORRUPT = '"unrecognized or corrupt CortexFS metadata"'


def offset(block):
    return (FS_FIRST + block) * SECTOR


def verify_boot(qemu, kernel, image, *, new):
    serial = boot(qemu, kernel, image, USER_DONE)
    common = ("[fs] both inode owners, modes and sizes verified",
              "[fs] visitor denied private read and both writes",
              "[fs] owner read private payload; visitor read public text",
              "[fs] EOF, cross-block read and invalid requests passed",
              "[sync] atomic and spinlock counters match",
              "[thread] exit A status=0x00", "[thread] exit B status=0x00")
    want = ((FORMATTED, *CREATED) if new else (MOUNTED,)) + common
    absent = (MOUNTED,) if new else (FORMATTED, *CREATED)
    for marker in want:
        if marker not in serial:
            raise RuntimeError(f"missing serial marker: {marker}")
    for marker in absent:
        if marker in serial:
            raise RuntimeError(f"unexpected serial marker: {marker}")


def verify_image(image, expected):
    actual = image.read_bytes()
    if actual != expected:
        raise RuntimeError("unexpected raw image bytes (including data outside the file system)")


def write_expected_files(expected):
    SUPER.pack_into(expected, offset(0), b"CORTEXFS", 1, SECTOR,
                    FS_END - FS_FIRST, 1, 2, 3, 16, 64)
    for slot, (name, mode, data) in enumerate(((b"notes.bin", 0o600, PRIVATE),
                                               (b"public.txt", 0o644, PUBLIC))):
        block = 3 + slot * 64
        INODE.pack_into(expected, offset(1) + slot * INODE.size,
                        len(data), OWNER, block, mode)
        DIRENT.pack_into(expected, offset(2) + slot * DIRENT.size, slot + 1, name)
        expected[offset(block):offset(block) + len(data)] = data


def reject_image(qemu, kernel, image, expected, title, byte_offset, bad_bytes):
    print(f"=== {title} ===", flush=True)
    invalid = bytearray(expected)
    invalid[byte_offset:byte_offset + len(bad_bytes)] = bad_bytes
    image.write_bytes(invalid)
    boot(qemu, kernel, image, CORRUPT)
    verify_image(image, invalid)
    print("[host] rejected image is byte-for-byte unchanged", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernel", type=Path, help="three-hart kernel.elf with FS_DEMO=1")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="cortex-ch12-") as directory:
        image = Path(directory) / "disk.img"
        expected = bytearray(IMAGE_SIZE)
        # Guards on the scratch sector, the file region's unused tail, and the swap region.
        expected[:SECTOR] = b"\x32" * SECTOR
        expected[(FS_END - 1) * SECTOR:FS_END * SECTOR] = b"\x5a" * SECTOR
        expected[FS_END * SECTOR:(FS_END + 1) * SECTOR] = b"\xa5" * SECTOR
        expected[-SECTOR:] = b"\x7e" * SECTOR
        image.write_bytes(expected)

        print("=== first boot: format and write two files ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, new=True)
        write_expected_files(expected)
        verify_image(image, expected)
        print("[host] superblock, directory, inodes and both payloads match exactly", flush=True)
        print("[host] scratch and swap guards unchanged", flush=True)

        print("=== reboot: same raw image ===", flush=True)
        verify_boot(args.qemu, args.kernel, image, new=False)
        verify_image(image, expected)
        print("[host] reboot left the entire image unchanged", flush=True)

        invalid = image.with_name("invalid.img")
        reject_image(args.qemu, args.kernel, invalid, expected, "foreign superblock",
                     offset(0), b"NOTCORTX")
        reject_image(args.qemu, args.kernel, invalid, expected, "blank superblock, nonblank tables",
                     offset(0), bytes(SECTOR))
        reject_image(args.qemu, args.kernel, invalid, expected, "inode extent redirected to swap",
                     offset(1) + 8, struct.pack("<I", FS_END - FS_FIRST))
        reject_image(args.qemu, args.kernel, invalid, expected, "duplicate directory name",
                     offset(2) + DIRENT.size + 4, b"notes.bin".ljust(28, b"\0"))
    print("[host] ch12 filesystem regression passed")


if __name__ == "__main__":
    main()
