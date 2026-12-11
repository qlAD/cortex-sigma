#include "fs/cortexfs.h"
#include "abi/disk_layout.h"
#include "drivers/virtio_blk.h"

enum {
    FS_VERSION = 1,
    FS_BLOCK_SIZE = BLK_SECTOR_SIZE,
    FS_REGION_BLOCKS = DISK_FS_END - DISK_FS_FIRST,
    SUPER_BLOCK = 0,
    INODES_BLOCK = 1,
    ROOT_BLOCK = 2,
    DATA_BLOCK = 3,
    INODE_COUNT = 16,
    FILE_BLOCKS = FS_FILE_MAX / FS_BLOCK_SIZE,
    MODE_MASK = 0777,
};

/* Little-endian on-disk records on RV64; every metadata table is one block. */
struct fs_super {
    char magic[8];
    uint32_t version;
    uint32_t block_size;
    uint32_t region_blocks;
    uint32_t inodes_block;
    uint32_t root_block;
    uint32_t data_block;
    uint32_t inode_count;
    uint32_t file_blocks;
    uint8_t reserved[472];
};

struct fs_inode {
    uint32_t size;
    uint32_t owner;
    uint32_t first_block;
    uint16_t mode;
    uint8_t reserved[18];
};

struct fs_dirent {
    uint32_t inode_no; /* 0 means empty; otherwise the inode table index + 1. */
    char name[FS_NAME_MAX + 1];
};

_Static_assert(sizeof(struct fs_super) == FS_BLOCK_SIZE, "superblock size");
_Static_assert(sizeof(struct fs_inode) * INODE_COUNT == FS_BLOCK_SIZE, "inode table size");
_Static_assert(sizeof(struct fs_dirent) * INODE_COUNT == FS_BLOCK_SIZE, "root directory size");
_Static_assert(FS_FILE_MAX % FS_BLOCK_SIZE == 0, "whole file data blocks");
_Static_assert(DATA_BLOCK + INODE_COUNT * FILE_BLOCKS <= FS_REGION_BLOCKS, "file extents fit");

static const struct fs_super expected_super = {
    .magic = {'C', 'O', 'R', 'T', 'E', 'X', 'F', 'S'},
    .version = FS_VERSION,
    .block_size = FS_BLOCK_SIZE,
    .region_blocks = FS_REGION_BLOCKS,
    .inodes_block = INODES_BLOCK,
    .root_block = ROOT_BLOCK,
    .data_block = DATA_BLOCK,
    .inode_count = INODE_COUNT,
    .file_blocks = FILE_BLOCKS,
};

static struct fs_inode inodes[INODE_COUNT];
static struct fs_dirent root[INODE_COUNT];
static uint8_t scratch[FS_BLOCK_SIZE];
static int mounted;

static int in_region(uint32_t block, unsigned int count)
{
    return count > 0 && block < FS_REGION_BLOCKS && count <= FS_REGION_BLOCKS - block;
}

static int read_blocks(uint32_t block, unsigned int count, void *dest)
{
    if (!in_region(block, count)) {
        return FS_ERR_IO;
    }
    return virtio_blk_read(DISK_FS_FIRST + block, count, dest);
}

static int write_blocks(uint32_t block, unsigned int count, const void *src)
{
    if (!in_region(block, count)) {
        return FS_ERR_IO;
    }
    return virtio_blk_write(DISK_FS_FIRST + block, count, src);
}

static uint32_t file_start(unsigned int slot)
{
    return DATA_BLOCK + slot * FILE_BLOCKS;
}

static int zero_bytes(const void *buf, unsigned int len)
{
    const uint8_t *p = buf;
    for (unsigned int i = 0; i < len; ++i) {
        if (p[i] != 0) {
            return 0;
        }
    }
    return 1;
}

static int bytes_equal(const void *a, const void *b, unsigned int len)
{
    const uint8_t *left = a;
    const uint8_t *right = b;
    for (unsigned int i = 0; i < len; ++i) {
        if (left[i] != right[i]) {
            return 0;
        }
    }
    return 1;
}

static void copy_bytes(uint8_t *dest, const uint8_t *src, unsigned int len)
{
    for (unsigned int i = 0; i < len; ++i) {
        dest[i] = src[i];
    }
}

static int name_length(const char *name)
{
    if (name == 0) {
        return FS_ERR_INVALID;
    }
    for (unsigned int i = 0; i <= FS_NAME_MAX; ++i) {
        char ch = name[i];
        if (ch == '\0') {
            if (i == 0 || (i == 1 && name[0] == '.') ||
                (i == 2 && name[0] == '.' && name[1] == '.')) {
                return FS_ERR_INVALID;
            }
            return (int)i;
        }
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.')) {
            return FS_ERR_INVALID;
        }
    }
    return FS_ERR_INVALID;
}

/* The caller has already validated both NUL-terminated names. */
static int same_name(const char *a, const char *b)
{
    while (*a == *b) {
        if (*a == '\0') {
            return 1;
        }
        ++a;
        ++b;
    }
    return 0;
}

int fs_mount(void)
{
    mounted = 0;
    if (virtio_blk_capacity() < DISK_SWAP_END ||
        read_blocks(SUPER_BLOCK, 1, scratch) != FS_OK ||
        read_blocks(INODES_BLOCK, 1, inodes) != FS_OK ||
        read_blocks(ROOT_BLOCK, 1, root) != FS_OK) {
        return FS_ERR_IO;
    }

    if (zero_bytes(scratch, sizeof(scratch))) {
        if (!zero_bytes(inodes, sizeof(inodes)) || !zero_bytes(root, sizeof(root))) {
            return FS_ERR_CORRUPT;
        }
        if (write_blocks(SUPER_BLOCK, 1, &expected_super) != FS_OK) {
            return FS_ERR_IO;
        }
        mounted = 1;
        return FS_FORMATTED;
    }
    if (!bytes_equal(scratch, &expected_super, sizeof(scratch))) {
        return FS_ERR_CORRUPT;
    }

    for (unsigned int i = 0; i < INODE_COUNT; ++i) {
        if (root[i].inode_no == 0) {
            continue;
        }
        if (root[i].inode_no != i + 1 || name_length(root[i].name) < 0 ||
            inodes[i].first_block != file_start(i) || inodes[i].size > FS_FILE_MAX ||
            (inodes[i].mode & ~MODE_MASK) != 0 ||
            !zero_bytes(inodes[i].reserved, sizeof(inodes[i].reserved))) {
            return FS_ERR_CORRUPT;
        }
        for (unsigned int prev = 0; prev < i; ++prev) {
            if (root[prev].inode_no != 0 && same_name(root[prev].name, root[i].name)) {
                return FS_ERR_CORRUPT;
            }
        }
    }
    mounted = 1;
    return FS_OK;
}

static int lookup(const char *name)
{
    if (!mounted) {
        return FS_ERR_IO;
    }
    if (name_length(name) < 0) {
        return FS_ERR_INVALID;
    }
    for (unsigned int i = 0; i < INODE_COUNT; ++i) {
        if (root[i].inode_no != 0 && same_name(root[i].name, name)) {
            return (int)i;
        }
    }
    return FS_ERR_NOT_FOUND;
}

int fs_create(const char *name, uint32_t owner, uint16_t mode)
{
    if ((mode & ~MODE_MASK) != 0) {
        return FS_ERR_INVALID;
    }
    int slot = lookup(name);
    if (slot != FS_ERR_NOT_FOUND) {
        return slot >= 0 ? FS_ERR_EXISTS : slot;
    }
    for (unsigned int i = 0; i < INODE_COUNT; ++i) {
        if (root[i].inode_no != 0) {
            continue;
        }
        inodes[i] = (struct fs_inode){.owner = owner, .first_block = file_start(i), .mode = mode};
        root[i] = (struct fs_dirent){.inode_no = i + 1};
        copy_bytes((uint8_t *)root[i].name, (const uint8_t *)name, (unsigned int)name_length(name));

        /* Publish the name only after the empty inode is stored. */
        if (write_blocks(INODES_BLOCK, 1, inodes) != FS_OK ||
            write_blocks(ROOT_BLOCK, 1, root) != FS_OK) {
            mounted = 0;
            return FS_ERR_IO;
        }
        return FS_OK;
    }
    return FS_ERR_FULL;
}

int fs_stat(const char *name, struct fs_info *info)
{
    if (info == 0) {
        return FS_ERR_INVALID;
    }
    int slot = lookup(name);
    if (slot < 0) {
        return slot;
    }
    const struct fs_inode *inode = &inodes[slot];
    *info = (struct fs_info){root[slot].inode_no, inode->size, inode->owner, inode->mode};
    return FS_OK;
}

static int can_access(const struct fs_inode *inode, uint32_t uid, unsigned int access)
{
    /* Owner and other classes only; group bits are stored but not consulted. */
    unsigned int bits = uid == inode->owner ? inode->mode >> 6 : inode->mode;
    return (bits & access) == access;
}

int fs_check_access(const char *name, uint32_t uid, unsigned int access)
{
    if (access == 0 || (access & ~(FS_ACCESS_READ | FS_ACCESS_WRITE)) != 0) {
        return FS_ERR_INVALID;
    }
    int slot = lookup(name);
    if (slot < 0) {
        return slot;
    }
    return can_access(&inodes[slot], uid, access) ? FS_OK : FS_ERR_DENIED;
}

static unsigned int whole_blocks(uint32_t bytes)
{
    unsigned int count = bytes / FS_BLOCK_SIZE;
    return count > BLK_MAX_SECTORS ? BLK_MAX_SECTORS : count;
}

int fs_read(const char *name, uint32_t uid, uint32_t offset, void *dest, uint32_t len)
{
    if (dest == 0 && len != 0) {
        return FS_ERR_INVALID;
    }
    int slot = lookup(name);
    if (slot < 0) {
        return slot;
    }
    const struct fs_inode *inode = &inodes[slot];
    if (!can_access(inode, uid, FS_ACCESS_READ)) {
        return FS_ERR_DENIED;
    }
    if (offset >= inode->size) {
        return 0;
    }
    if (len > inode->size - offset) {
        len = inode->size - offset;
    }

    uint8_t *out = dest;
    uint32_t done = 0;
    while (done < len) {
        uint32_t pos = offset + done;
        uint32_t block = inode->first_block + pos / FS_BLOCK_SIZE;
        unsigned int skip = pos % FS_BLOCK_SIZE;
        unsigned int count = skip == 0 ? whole_blocks(len - done) : 0;
        unsigned int bytes = count * FS_BLOCK_SIZE;
        if (count != 0) {
            if (read_blocks(block, count, out + done) != FS_OK) {
                return FS_ERR_IO;
            }
        } else {
            bytes = FS_BLOCK_SIZE - skip;
            if (bytes > len - done) {
                bytes = len - done;
            }
            if (read_blocks(block, 1, scratch) != FS_OK) {
                return FS_ERR_IO;
            }
            copy_bytes(out + done, scratch + skip, bytes);
        }
        done += bytes;
    }
    return (int)done;
}

int fs_write(const char *name, uint32_t uid, const void *src, uint32_t len)
{
    if ((src == 0 && len != 0) || len > FS_FILE_MAX) {
        return FS_ERR_INVALID;
    }
    int slot = lookup(name);
    if (slot < 0) {
        return slot;
    }
    struct fs_inode *inode = &inodes[slot];
    if (!can_access(inode, uid, FS_ACCESS_WRITE)) {
        return FS_ERR_DENIED;
    }

    const uint8_t *in = src;
    uint32_t done = 0;
    while (done < len) {
        const uint8_t *payload = in + done;
        unsigned int count = whole_blocks(len - done);
        unsigned int bytes = count * FS_BLOCK_SIZE;
        if (count == 0) {
            bytes = len - done;
            copy_bytes(scratch, payload, bytes);
            for (unsigned int i = bytes; i < sizeof(scratch); ++i) {
                scratch[i] = 0;
            }
            payload = scratch;
            count = 1;
        }
        if (write_blocks(inode->first_block + done / FS_BLOCK_SIZE, count, payload) != FS_OK) {
            mounted = 0;
            return FS_ERR_IO;
        }
        done += bytes;
    }
    inode->size = len;
    if (write_blocks(INODES_BLOCK, 1, inodes) != FS_OK) {
        mounted = 0;
        return FS_ERR_IO;
    }
    return FS_OK;
}

int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1])
{
    if (!mounted || cursor == 0 || name == 0) {
        return FS_ERR_INVALID;
    }
    while (*cursor < INODE_COUNT) {
        const struct fs_dirent *entry = &root[(*cursor)++];
        if (entry->inode_no != 0) {
            copy_bytes((uint8_t *)name, (const uint8_t *)entry->name,
                       FS_NAME_MAX + 1);
            return 1;
        }
    }
    return 0;
}
