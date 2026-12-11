#ifndef CORTEX_ABI_DISK_LAYOUT_H
#define CORTEX_ABI_DISK_LAYOUT_H

/* Raw image layout, in 512-byte sectors; end addresses are exclusive. */
#define DISK_SCRATCH_SECTOR  0ul
#define DISK_FS_FIRST        1ul
#define DISK_FS_END          12288ul
#define DISK_SWAP_FIRST      DISK_FS_END
#define DISK_SWAP_END        16384ul

#endif
