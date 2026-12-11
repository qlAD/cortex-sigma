#include "selftest/selftest.h"
#include "kernel/panic.h"
#include "drivers/uart.h"
#include "mm/page_allocator.h"
#include "mm/swap.h"

static uint8_t pattern(unsigned long offset, uint8_t seed)
{
    /* Adjacent sectors must not have the same contents. */
    return (uint8_t)(seed + offset + (offset >> 8));
}

static void fill(uint8_t *buf, unsigned long size, uint8_t seed)
{
    for (unsigned long i = 0; i < size; ++i) {
        buf[i] = pattern(i, seed);
    }
}

static int matches(const uint8_t *buf, unsigned long size, uint8_t seed)
{
    for (unsigned long i = 0; i < size; ++i) {
        if (buf[i] != pattern(i, seed)) {
            return 0;
        }
    }
    return 1;
}

void disk_test_run(void)
{
    uint64_t sectors = virtio_blk_capacity();
    KASSERT(sectors >= DISK_SWAP_END && "disk image too small (need at least 8 MiB)");
    uart_puts("[disk] modern virtio-blk ready; image has at least 8 MiB\n");

    uint8_t *buf = page_alloc();
    KASSERT(buf != 0);

    KASSERT(virtio_blk_read(DISK_SCRATCH_SECTOR, 1, buf) == 0);
    if (matches(buf, BLK_SECTOR_SIZE, 0x53)) {
        uart_puts("[disk] scratch sector retained from a previous boot\n");
    } else {
        for (unsigned int i = 0; i < BLK_SECTOR_SIZE; ++i) {
            KASSERT(buf[i] == 0 && "scratch sector is not blank or a Cortex test pattern");
        }
        fill(buf, BLK_SECTOR_SIZE, 0x53);
        KASSERT(virtio_blk_write(DISK_SCRATCH_SECTOR, 1, buf) == 0);
        fill(buf, BLK_SECTOR_SIZE, 0);
        KASSERT(virtio_blk_read(DISK_SCRATCH_SECTOR, 1, buf) == 0);
        KASSERT(matches(buf, BLK_SECTOR_SIZE, 0x53));
        uart_puts("[disk] scratch sector written and read back\n");
    }

    fill(buf, PAGE_SIZE, 0x13);
    KASSERT(swap_write(0, buf) == 0);
    fill(buf, PAGE_SIZE, 0xa7);
    KASSERT(swap_write(SWAP_SLOT_COUNT - 1, buf) == 0);
    KASSERT(swap_read(0, buf) == 0 && matches(buf, PAGE_SIZE, 0x13));
    KASSERT(swap_read(SWAP_SLOT_COUNT - 1, buf) == 0 && matches(buf, PAGE_SIZE, 0xa7));
    uart_puts("[swap] first and last slots passed 4 KiB read/write\n");

    KASSERT(virtio_blk_read(sectors - 1, 2, buf) == -1);
    KASSERT(virtio_blk_write(sectors, 1, buf) == -1);
    KASSERT(swap_read(SWAP_SLOT_COUNT, buf) == -1);
    KASSERT(swap_write(SWAP_SLOT_COUNT, buf) == -1);
    uart_puts("[disk] out-of-range sectors and swap slots rejected\n");
    page_free(buf);
}
