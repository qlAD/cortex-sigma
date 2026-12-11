#ifndef CORTEX_MM_ADDRESS_SPACE_H
#define CORTEX_MM_ADDRESS_SPACE_H

#include "abi/user_layout.h"

struct vm_pager;

enum {
    VM_PTE_V = 1u << 0,
    VM_PTE_R = 1u << 1,
    VM_PTE_W = 1u << 2,
    VM_PTE_X = 1u << 3,
    VM_PTE_U = 1u << 4,
    VM_PTE_A = 1u << 6,
    VM_PTE_D = 1u << 7,
};

enum { VM_COPY_OK = 0, VM_COPY_FAULT = -1, VM_COPY_TOO_LONG = -2 };

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa, int executable);
void vm_space_unmap_stack(unsigned long *root, unsigned long va);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);
void vm_init(void);

int vm_user_range_ok(unsigned long *root, struct vm_pager *pager,
                     unsigned long addr, unsigned long len, int write);
int vm_copyin(unsigned long *root, struct vm_pager *pager, void *dst,
              unsigned long src, unsigned long len);
int vm_copyout(unsigned long *root, struct vm_pager *pager, unsigned long dst,
               const void *src, unsigned long len);
int vm_copyinstr(unsigned long *root, struct vm_pager *pager, char *dst,
                 unsigned long src, unsigned long capacity);

/* Pager-facing page-table operations; callers must preserve address-space ownership. */
unsigned long vm_pte_from_pa(unsigned long pa);
unsigned long vm_pa_from_pte(unsigned long pte);
unsigned long *vm_walk_leaf(unsigned long *root, unsigned long va, int create);
void vm_fence_page(unsigned long va);
unsigned long *vm_active_root(void);
unsigned long *vm_kernel_root(void);

#endif
