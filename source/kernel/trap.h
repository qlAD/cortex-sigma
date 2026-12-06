#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

#include <stddef.h>

struct trap_frame {
    unsigned long ra;
    unsigned long t[7];
    unsigned long a[8];
    unsigned long user_sp;
    unsigned long from_user;
};

_Static_assert(offsetof(struct trap_frame, a) == 64, "a0 offset");
_Static_assert(offsetof(struct trap_frame, user_sp) == 128, "user sp offset");
_Static_assert(offsetof(struct trap_frame, from_user) == 136, "origin offset");
_Static_assert(sizeof(struct trap_frame) == 144, "trap frame size");

void trap_init(void);
void trap_self_test(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);

#endif