#include "swap.h"
#include "../kernel/panic.h"

#define SLOT_WORD_BITS 64u
static uint64_t slot_map[(SWAP_SLOT_COUNT + SLOT_WORD_BITS - 1) / SLOT_WORD_BITS];

_Static_assert(PAGE_SIZE % BLK_SECTOR_SIZE == 0 && SWAP_SECTORS_PER_SLOT <= BLK_MAX_SECTORS,
               "one swap page must fit in a block request");
_Static_assert((DISK_SWAP_END - DISK_SWAP_FIRST) % SWAP_SECTORS_PER_SLOT == 0,
               "swap region must contain whole slots");

static uint64_t slot_mask(unsigned int slot)
{
    return UINT64_C(1) << (slot % SLOT_WORD_BITS);
}

int swap_slot_alloc(void)
{
    for (unsigned int slot = 0; slot < SWAP_SLOT_COUNT; ++slot) {
        uint64_t *word = &slot_map[slot / SLOT_WORD_BITS];
        uint64_t mask = slot_mask(slot);
        if ((*word & mask) == 0) {
            *word |= mask;
            return (int)slot;
        }
    }
    return -1;
}

void swap_slot_free(unsigned int slot)
{
    KASSERT(slot < SWAP_SLOT_COUNT);
    uint64_t *word = &slot_map[slot / SLOT_WORD_BITS];
    uint64_t mask = slot_mask(slot);
    KASSERT((*word & mask) != 0);
    *word &= ~mask;
}

unsigned int swap_slots_used(void)
{
    unsigned int used = 0;
    for (unsigned int slot = 0; slot < SWAP_SLOT_COUNT; ++slot) {
        used += (slot_map[slot / SLOT_WORD_BITS] & slot_mask(slot)) != 0;
    }
    return used;
}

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
