#ifndef CORTEX_MM_SWAP_H
#define CORTEX_MM_SWAP_H

#include "../abi/disk_layout.h"
#include "../drivers/virtio_blk.h"
#include "page.h"

#define SWAP_SECTORS_PER_SLOT (PAGE_SIZE / BLK_SECTOR_SIZE)
#define SWAP_SLOT_COUNT ((DISK_SWAP_END - DISK_SWAP_FIRST) / SWAP_SECTORS_PER_SLOT)

/* Each call transfers PAGE_SIZE bytes. The caller owns the slot and buffer. */
int swap_read(unsigned long slot, void *page);
int swap_write(unsigned long slot, const void *page);

#endif
