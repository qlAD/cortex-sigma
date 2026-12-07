#ifndef CORTEX_MM_VM_H
#define CORTEX_MM_VM_H

#include "../abi/user_layout.h"

#ifndef VM_ANON_RESIDENT_LIMIT
#define VM_ANON_RESIDENT_LIMIT 3u
#endif

/* Zero-initialize with the address space; pinned pages do not count here. */
struct vm_pager {
    unsigned int backing[USER_ANON_PAGES]; /* 0 = none, otherwise swap slot + 1. */
    unsigned int hand;
    unsigned int resident;
    unsigned int peak;
    unsigned int zero_faults;
    unsigned int swap_ins;
    unsigned int swap_outs;
    unsigned int second_chances;
    unsigned int access_faults;
};

/* Accept only load/store faults in this space's anonymous window. */
int vm_pager_fault(unsigned long *root, struct vm_pager *pager, unsigned long addr);
/* Clear managed pages and slots after switching away from this root. */
void vm_pager_destroy(unsigned long *root, struct vm_pager *pager);

enum { VM_COPY_OK = 0, VM_COPY_FAULT = -1, VM_COPY_TOO_LONG = -2 };
/* The active user root is required. A null pager disallows absent pages. */
int vm_user_range_ok(unsigned long *root, struct vm_pager *pager,
                     unsigned long addr, unsigned long len, int write);
int vm_copyin(unsigned long *root, struct vm_pager *pager, void *dst,
              unsigned long src, unsigned long len);
int vm_copyout(unsigned long *root, struct vm_pager *pager, unsigned long dst,
               const void *src, unsigned long len);
int vm_copyinstr(unsigned long *root, struct vm_pager *pager, char *dst,
                 unsigned long src, unsigned long capacity);

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable);
void vm_space_unmap_stack(unsigned long *root, unsigned long va);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);

void vm_init(void);

#endif