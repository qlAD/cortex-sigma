#ifndef CORTEX_MM_VM_H
#define CORTEX_MM_VM_H

void vm_init(void);
void vm_map_user_page(unsigned long va, void *pa, int executable);

#endif