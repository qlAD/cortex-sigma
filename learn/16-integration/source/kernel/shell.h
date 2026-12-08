#ifndef CORTEX_KERNEL_SHELL_H
#define CORTEX_KERNEL_SHELL_H

struct trap_frame;

_Noreturn void shell_run(void);
int shell_user_active(void);
unsigned long shell_user_trap(struct trap_frame *frame, unsigned long cause,
                              unsigned long pc);

#endif
