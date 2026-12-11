#ifndef CORTEX_KERNEL_USER_RUNTIME_H
#define CORTEX_KERNEL_USER_RUNTIME_H

struct trap_frame;

_Noreturn void user_runtime_run(void);
int user_runtime_page_fault(unsigned long addr);
unsigned long user_runtime_preempt(struct trap_frame *frame, unsigned long pc);

unsigned long user_runtime_yield(struct trap_frame *frame, unsigned long next_pc);
unsigned long user_runtime_exit(struct trap_frame *frame, unsigned int status);
unsigned long user_runtime_mutex_lock(struct trap_frame *frame, unsigned long next_pc);
unsigned long user_runtime_mutex_unlock(struct trap_frame *frame, unsigned long next_pc);
long user_runtime_file_syscall(unsigned long number, const unsigned long args[3]);

#endif
