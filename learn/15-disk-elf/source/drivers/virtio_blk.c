#include "virtio_blk.h"
#include "../kernel/panic.h"

/* Modern virtio-mmio register offsets. */
enum {
    MMIO_MAGIC = 0x000, MMIO_VERSION = 0x004, MMIO_DEVICE_ID = 0x008,
    MMIO_DEVICE_FEATURES = 0x010, MMIO_DEVICE_FEATURES_SEL = 0x014,
    MMIO_DRIVER_FEATURES = 0x020, MMIO_DRIVER_FEATURES_SEL = 0x024,
    MMIO_QUEUE_SEL = 0x030, MMIO_QUEUE_NUM_MAX = 0x034,
    MMIO_QUEUE_NUM = 0x038, MMIO_QUEUE_READY = 0x044,
    MMIO_QUEUE_NOTIFY = 0x050, MMIO_INTERRUPT_STATUS = 0x060,
    MMIO_INTERRUPT_ACK = 0x064, MMIO_STATUS = 0x070,
    MMIO_QUEUE_DESC = 0x080, MMIO_QUEUE_AVAIL = 0x090, MMIO_QUEUE_USED = 0x0a0,
    MMIO_CONFIG_GENERATION = 0x0fc, MMIO_CONFIG = 0x100,
};

enum {
    STATUS_ACKNOWLEDGE = 1, STATUS_DRIVER = 2, STATUS_DRIVER_OK = 4,
    STATUS_FEATURES_OK = 8, STATUS_FAILED = 128,
    FEATURE_RO = 1u << 5, FEATURE_VERSION_1_HI = 1u << 0,
    DESC_NEXT = 1, DESC_WRITE = 2, AVAIL_NO_INTERRUPT = 1,
    BLK_IN = 0, BLK_OUT = 1,
    QUEUE_SIZE = 8, TIMEOUT_TICKS = 100000000, /* 10 s on QEMU virt */
};

struct descriptor {
    uint64_t addr;
    uint32_t len;
    uint16_t flags;
    uint16_t next;
};

struct avail_ring {
    uint16_t flags;
    uint16_t idx;
    uint16_t ring[QUEUE_SIZE];
    uint16_t used_event; /* Unused: EVENT_IDX is not negotiated. */
};

struct used_elem {
    uint32_t id;
    uint32_t len;
};

struct used_ring {
    uint16_t flags;
    uint16_t idx;
    struct used_elem ring[QUEUE_SIZE];
    uint16_t avail_event; /* Unused: EVENT_IDX is not negotiated. */
};

struct request_header {
    uint32_t type;
    uint32_t reserved;
    uint64_t sector;
};

_Static_assert(sizeof(struct descriptor) == 16, "virtio descriptor layout");
_Static_assert(sizeof(struct request_header) == 16, "virtio-blk header layout");

static uintptr_t mmio_base;
static uint64_t capacity;
static uint16_t last_used;

/* In identity-mapped kernel RAM: descriptor addresses are guest physical. */
static _Alignas(16) struct descriptor desc[QUEUE_SIZE];
static _Alignas(2) struct avail_ring avail;
static _Alignas(4) volatile struct used_ring used;
static struct request_header header;
static uint8_t bounce[BLK_MAX_SECTORS * BLK_SECTOR_SIZE];
static volatile uint8_t status_byte;

static void io_fence(void)
{
    __asm__ volatile ("fence iorw, iorw" ::: "memory");
}

static uint32_t read_reg(uintptr_t base, unsigned int offset)
{
    uint32_t value = *(volatile uint32_t *)(base + offset);
    io_fence();
    return value;
}

static void write_reg(unsigned int offset, uint32_t value)
{
    *(volatile uint32_t *)(mmio_base + offset) = value;
    io_fence();
}

static void write_addr(unsigned int offset, uintptr_t pa)
{
    write_reg(offset, (uint32_t)pa);
    write_reg(offset + 4, (uint32_t)(pa >> 32));
}

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

static void init_require(int ok, const char *reason)
{
    if (!ok) {
        write_reg(MMIO_STATUS, read_reg(mmio_base, MMIO_STATUS) | STATUS_FAILED);
        panic_at(__FILE__, __LINE__, reason);
    }
}

void virtio_blk_init(void)
{
    for (unsigned int i = 0; i < VIRTIO_MMIO_SLOTS; ++i) {
        uintptr_t base = VIRTIO_MMIO_BASE + i * VIRTIO_MMIO_STRIDE;
        if (read_reg(base, MMIO_MAGIC) == 0x74726976u &&
            read_reg(base, MMIO_DEVICE_ID) == 2) {
            mmio_base = base;
            break;
        }
    }
    KASSERT(mmio_base != 0 && "virtio-blk device not found");
    KASSERT(read_reg(mmio_base, MMIO_VERSION) == 2 && "modern virtio-mmio required");

    write_reg(MMIO_STATUS, 0);
    unsigned long started = read_time();
    while (read_reg(mmio_base, MMIO_STATUS) != 0) {
        KASSERT(read_time() - started < TIMEOUT_TICKS);
    }
    unsigned int state = STATUS_ACKNOWLEDGE;
    write_reg(MMIO_STATUS, state);
    state |= STATUS_DRIVER;
    write_reg(MMIO_STATUS, state);

    write_reg(MMIO_DEVICE_FEATURES_SEL, 0);
    init_require((read_reg(mmio_base, MMIO_DEVICE_FEATURES) & FEATURE_RO) == 0,
                 "virtio-blk image must be writable");
    write_reg(MMIO_DEVICE_FEATURES_SEL, 1);
    init_require((read_reg(mmio_base, MMIO_DEVICE_FEATURES) & FEATURE_VERSION_1_HI) != 0,
                 "VIRTIO_F_VERSION_1 unavailable");
    write_reg(MMIO_DRIVER_FEATURES_SEL, 0);
    write_reg(MMIO_DRIVER_FEATURES, 0);
    write_reg(MMIO_DRIVER_FEATURES_SEL, 1);
    write_reg(MMIO_DRIVER_FEATURES, FEATURE_VERSION_1_HI);
    state |= STATUS_FEATURES_OK;
    write_reg(MMIO_STATUS, state);
    init_require((read_reg(mmio_base, MMIO_STATUS) & STATUS_FEATURES_OK) != 0,
                 "virtio-blk feature negotiation failed");

    write_reg(MMIO_QUEUE_SEL, 0);
    init_require(read_reg(mmio_base, MMIO_QUEUE_READY) == 0 &&
                 read_reg(mmio_base, MMIO_QUEUE_NUM_MAX) >= QUEUE_SIZE,
                 "virtio-blk queue 0 unavailable");
    write_reg(MMIO_QUEUE_NUM, QUEUE_SIZE);
    write_addr(MMIO_QUEUE_DESC, (uintptr_t)desc);
    write_addr(MMIO_QUEUE_AVAIL, (uintptr_t)&avail);
    write_addr(MMIO_QUEUE_USED, (uintptr_t)&used);
    avail.flags = AVAIL_NO_INTERRUPT;
    io_fence();
    write_reg(MMIO_QUEUE_READY, 1);
    write_reg(MMIO_STATUS, state | STATUS_DRIVER_OK);

    /* Capacity is in 512-byte sectors. Retry if the config changed mid-read. */
    started = read_time();
    for (;;) {
        uint32_t generation = read_reg(mmio_base, MMIO_CONFIG_GENERATION);
        uint32_t lo = read_reg(mmio_base, MMIO_CONFIG);
        uint32_t hi = read_reg(mmio_base, MMIO_CONFIG + 4);
        if (generation == read_reg(mmio_base, MMIO_CONFIG_GENERATION)) {
            capacity = ((uint64_t)hi << 32) | lo;
            break;
        }
        KASSERT(read_time() - started < TIMEOUT_TICKS);
    }
}

uint64_t virtio_blk_capacity(void)
{
    return capacity;
}

static int transfer(uint64_t sector, unsigned int count,
                    const uint8_t *src, uint8_t *dest)
{
    if ((src == 0 && dest == 0) || count == 0 || count > BLK_MAX_SECTORS ||
        sector >= capacity || count > capacity - sector) {
        return -1;
    }

    uint32_t bytes = count * BLK_SECTOR_SIZE;
    header = (struct request_header){src ? BLK_OUT : BLK_IN, 0, sector};
    if (src != 0) {
        for (uint32_t i = 0; i < bytes; ++i) {
            bounce[i] = src[i];
        }
    }
    status_byte = 0xff;
    desc[0] = (struct descriptor){(uintptr_t)&header, sizeof(header), DESC_NEXT, 1};
    desc[1] = (struct descriptor){(uintptr_t)bounce, bytes,
                                  DESC_NEXT | (src ? 0 : DESC_WRITE), 2};
    desc[2] = (struct descriptor){(uintptr_t)&status_byte, 1, DESC_WRITE, 0};

    uint16_t offered = avail.idx;
    avail.ring[offered % QUEUE_SIZE] = 0;
    io_fence();
    avail.idx = (uint16_t)(offered + 1);
    io_fence();
    write_reg(MMIO_QUEUE_NOTIFY, 0);

    unsigned long started = read_time();
    uint16_t completed;
    while ((completed = used.idx) == last_used) {
        /* Timeout is fatal: the device may still own the DMA buffers. */
        KASSERT(read_time() - started < TIMEOUT_TICKS && "virtio-blk I/O timeout");
    }
    io_fence();
    unsigned int slot = last_used % QUEUE_SIZE;
    KASSERT(completed == (uint16_t)(last_used + 1) && used.ring[slot].id == 0);
    last_used = completed;

    if (read_reg(mmio_base, MMIO_INTERRUPT_STATUS) & 1u) {
        write_reg(MMIO_INTERRUPT_ACK, 1);
    }
    if (status_byte != 0 || used.ring[slot].len != (src ? 1 : bytes + 1)) {
        return -1;
    }
    if (dest != 0) {
        for (uint32_t i = 0; i < bytes; ++i) {
            dest[i] = bounce[i];
        }
    }
    return 0;
}

int virtio_blk_read(uint64_t sector, unsigned int count, void *dest)
{
    return transfer(sector, count, 0, dest);
}

int virtio_blk_write(uint64_t sector, unsigned int count, const void *src)
{
    return transfer(sector, count, src, 0);
}
