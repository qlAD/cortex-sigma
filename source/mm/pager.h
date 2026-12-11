#ifndef CORTEX_MM_PAGER_H
#define CORTEX_MM_PAGER_H

#include "abi/user_layout.h"

#ifndef VM_ANON_RESIDENT_LIMIT
#define VM_ANON_RESIDENT_LIMIT 3u
#endif

struct vm_pager {
    unsigned int backing[USER_ANON_PAGES];
    unsigned int hand;
    unsigned int resident;
    unsigned int peak;
    unsigned int zero_faults;
    unsigned int swap_ins;
    unsigned int swap_outs;
    unsigned int second_chances;
    unsigned int access_faults;
};

int vm_pager_fault(unsigned long *root, struct vm_pager *pager, unsigned long addr);
void vm_pager_destroy(unsigned long *root, struct vm_pager *pager);

#endif
