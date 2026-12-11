#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

#include <stddef.h>

struct trap_frame {
    unsigned long ra;
    unsigned long t[7];
    unsigned long a[8];
    unsigned long user_sp;
    unsigned long from_user;

    unsigned long s[12];
    unsigned long gp;
    unsigned long tp;
};

_Static_assert(offsetof(struct trap_frame, s) == 144, "s0 offset");
_Static_assert(offsetof(struct trap_frame, gp) == 240, "gp offset");
_Static_assert(offsetof(struct trap_frame, tp) == 248, "tp offset");
_Static_assert(sizeof(struct trap_frame) == 256, "trap frame size");

void trap_init(void);
unsigned int trap_supervisor_ecall_count(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);
void timer_user_start(void);
void timer_user_stop(void);

#endif
