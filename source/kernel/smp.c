#include "kernel/smp.h"
#include "kernel/sync.h"
#include "kernel/panic.h"
#include "trap.h"
#include "drivers/uart.h"

enum { HART_LIMIT = 3 };

_Static_assert(CORTEX_BOOT_HARTS >= 1 && CORTEX_BOOT_HARTS <= HART_LIMIT,
               "chapter supports one to three harts");

extern unsigned int boot_ready;
static unsigned long boot_satp;
static unsigned int online[HART_LIMIT];

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

void smp_start(void)
{
    __asm__ volatile ("csrr %0, satp" : "=r"(boot_satp));
    KASSERT((boot_satp >> 60) == 8);
    __atomic_store_n(&online[0], 1, __ATOMIC_RELEASE);
    __atomic_store_n(&boot_ready, 1, __ATOMIC_RELEASE);

    unsigned long started = read_time();
    for (unsigned int hart = 0; hart < CORTEX_BOOT_HARTS; ++hart) {
        while (__atomic_load_n(&online[hart], __ATOMIC_ACQUIRE) == 0) {
            KASSERT(read_time() - started < 100000000ul);
        }
        uart_puts("[smp] hart ");
        uart_putc((char)('0' + hart));
        uart_puts(" online in S-mode\n");
    }
    sync_hart_run(0, CORTEX_BOOT_HARTS);
    sync_verify(CORTEX_BOOT_HARTS);
}

_Noreturn void smp_secondary(unsigned long hart)
{
    while (__atomic_load_n(&boot_ready, __ATOMIC_ACQUIRE) == 0) {
    }

    KASSERT(hart > 0 && hart < HART_LIMIT);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(boot_satp) : "memory");
    trap_init();
    __atomic_store_n(&online[hart], 1, __ATOMIC_RELEASE);
    sync_hart_run((unsigned int)hart, CORTEX_BOOT_HARTS);

    for (;;) {
        __asm__ volatile ("wfi");
    }
}