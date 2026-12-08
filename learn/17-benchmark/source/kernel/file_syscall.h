#ifndef CORTEX_KERNEL_FILE_SYSCALL_H
#define CORTEX_KERNEL_FILE_SYSCALL_H

#include <stdint.h>
#include "../abi/syscall.h"

struct vm_pager;

struct file_handle {
    char name[ABI_FILE_NAME_MAX + 1];
    unsigned int flags; /* Zero marks a free slot. */
    uint32_t offset;
};

struct file_table {
    uint32_t uid;
    struct file_handle handles[ABI_FILE_FDS];
};

long file_syscall(struct file_table *table, unsigned long *root, struct vm_pager *pager,
                  unsigned long number, const unsigned long args[3]);
void file_close_all(struct file_table *table);

#endif
