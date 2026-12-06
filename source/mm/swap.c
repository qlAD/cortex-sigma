#include "swap.h"

_Static_assert(PAGE_SIZE % BLK_SECTOR_SIZE == 0 && SWAP_SECTORS_PER_SLOT <= BLK_MAX_SECTORS,
               "one swap page must fit in a block request");
_Static_assert((DISK_SWAP_END - DISK_SWAP_FIRST) % SWAP_SECTORS_PER_SLOT == 0,
               "swap region must contain whole slots");

static uint64_t slot_sector(unsigned long slot)
{
    return DISK_SWAP_FIRST + slot * SWAP_SECTORS_PER_SLOT;
}

int swap_read(unsigned long slot, void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_read(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}

int swap_write(unsigned long slot, const void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_write(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}
