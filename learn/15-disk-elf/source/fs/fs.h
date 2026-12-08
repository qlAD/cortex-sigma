#ifndef CORTEX_FS_FS_H
#define CORTEX_FS_FS_H

#include <stdint.h>

#define FS_NAME_MAX 27u
#define FS_FILE_MAX (32u * 1024u)

/* FS_FORMATTED is returned only by fs_mount() on a blank image. */
enum {
    FS_OK = 0,
    FS_FORMATTED = 1,
    FS_ERR_IO = -1,
    FS_ERR_CORRUPT = -2,
    FS_ERR_NOT_FOUND = -3,
    FS_ERR_EXISTS = -4,
    FS_ERR_DENIED = -5,
    FS_ERR_INVALID = -6,
    FS_ERR_FULL = -7,
};

enum { FS_ACCESS_READ = 4, FS_ACCESS_WRITE = 2 };

struct fs_info {
    uint32_t inode_no;
    uint32_t size;
    uint32_t owner;
    uint16_t mode;
};

/* Single caller, trusted kernel buffers and uid, one root-level name per file. */
int fs_mount(void);
int fs_create(const char *name, uint32_t owner, uint16_t mode);
int fs_stat(const char *name, struct fs_info *info);
int fs_check_access(const char *name, uint32_t uid, unsigned int access);
/* Read up to len bytes, returning the actual count (0 at EOF) or an error. */
int fs_read(const char *name, uint32_t uid, uint32_t offset, void *dest, uint32_t len);
/* Replace the entire file, returning FS_OK or an error. */
int fs_write(const char *name, uint32_t uid, const void *src, uint32_t len);

int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1]);

#endif
