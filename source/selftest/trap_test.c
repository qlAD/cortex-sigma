#include "selftest/selftest.h"
#include "kernel/panic.h"
#include "kernel/trap.h"

void trap_test_run(void)
{
    unsigned int before = trap_supervisor_ecall_count();
    __asm__ volatile ("ecall" ::: "memory");
    KASSERT(trap_supervisor_ecall_count() == before + 1);
}
