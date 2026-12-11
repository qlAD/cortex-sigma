"""Shared constants and constructors for disposable CortexFS images."""

import struct


SECTOR = 512
PAGE = 4096
IMAGE_SIZE = 8 * 1024 * 1024
FS_FIRST = 1
FS_END = 12288
SWAP_START = FS_END * SECTOR
SUPER = struct.Struct("<8s8I472x")
INODE = struct.Struct("<IIIH18x")
DIRENT = struct.Struct("<I28s")
OWNER = 1000


def block_offset(block):
    return (FS_FIRST + block) * SECTOR


def blank_image(fill=0):
    return bytearray([fill]) * IMAGE_SIZE
