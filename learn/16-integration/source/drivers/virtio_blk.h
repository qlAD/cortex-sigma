#ifndef CORTEX_DRIVERS_VIRTIO_BLK_H
#define CORTEX_DRIVERS_VIRTIO_BLK_H

#include <stdint.h>

/* QEMU virt's eight virtio-mmio slots, one 4 KiB page each. */
#define VIRTIO_MMIO_BASE   0x10001000ul
#define VIRTIO_MMIO_STRIDE 0x1000ul
#define VIRTIO_MMIO_SLOTS  8u

#define BLK_SECTOR_SIZE     512u
#define BLK_MAX_SECTORS     8u

/* One polling caller at a time. Buffers are kernel addresses, not user VAs. */
void virtio_blk_init(void);
uint64_t virtio_blk_capacity(void);
int virtio_blk_read(uint64_t sector, unsigned int count, void *dest);
int virtio_blk_write(uint64_t sector, unsigned int count, const void *src);

#endif
