#ifndef CORTEX_KERNEL_SYSCALL_H
#define CORTEX_KERNEL_SYSCALL_H

struct trap_frame;

unsigned long syscall_dispatch(struct trap_frame *frame, unsigned long next_pc);

#endif
