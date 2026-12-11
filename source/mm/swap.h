#ifndef CORTEX_MM_SWAP_H
#define CORTEX_MM_SWAP_H

#include "abi/disk_layout.h"
#include "drivers/virtio_blk.h"
#include "mm/page_allocator.h"

#define SWAP_SECTORS_PER_SLOT (PAGE_SIZE / BLK_SECTOR_SIZE)
#define SWAP_SLOT_COUNT ((DISK_SWAP_END - DISK_SWAP_FIRST) / SWAP_SECTORS_PER_SLOT)

/* Pager ownership; only hart 0 allocates and frees slots. */
int swap_slot_alloc(void);
void swap_slot_free(unsigned int slot);
unsigned int swap_slots_used(void);

/* Raw whole-page I/O. Live paging callers must hold the slot until I/O completes. */
int swap_read(unsigned long slot, void *page);
int swap_write(unsigned long slot, const void *page);

#endif
