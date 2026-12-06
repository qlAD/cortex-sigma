#ifndef CORTEX_KERNEL_ELF_LOAD_H
#define CORTEX_KERNEL_ELF_LOAD_H

#include <stdint.h>

enum { ELF_INVALID = -20, ELF_NO_MEMORY = -21 };

struct loaded_elf {
    unsigned long *root;
    unsigned long entry;
    unsigned long stack_top;
};

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image);
void elf_release(struct loaded_elf *image);

#endif
