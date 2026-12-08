#ifndef CORTEX_MM_VM_H
#define CORTEX_MM_VM_H

#include "../abi/user_layout.h"

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable);
void vm_space_unmap_stack(unsigned long *root, unsigned long va);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);

void vm_init(void);

#endif