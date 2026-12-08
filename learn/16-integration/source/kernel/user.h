#ifndef CORTEX_KERNEL_USER_H
#define CORTEX_KERNEL_USER_H

struct trap_frame;

_Noreturn void user_run(void);
int user_page_fault(unsigned long addr);
unsigned long user_preempt(struct trap_frame *frame, unsigned long pc);
unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc);

#endif