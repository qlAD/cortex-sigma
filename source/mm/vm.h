#ifndef CORTEX_MM_VM_H
#define CORTEX_MM_VM_H

#define USER_TEXT_VA 0x20000000ul
#define USER_STACK_VA 0x20002000ul

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);

void vm_init(void);

#endif