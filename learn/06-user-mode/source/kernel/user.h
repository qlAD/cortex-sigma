#ifndef CORTEX_KERNEL_USER_H
#define CORTEX_KERNEL_USER_H

struct trap_frame;

_Noreturn void user_run(void);
void user_syscall(struct trap_frame *frame);

#endif