#include "boot.h"
#include "panic.h"
#include "../drivers/uart.h"
#include "trap.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    KASSERT(boot_stage == BOOT_STAGE_S_READY);
#if CORTEX_PANIC_TEST
    KASSERT(0 && "ch03 forced panic");
#endif

    trap_init();
    trap_self_test();
    uart_puts("[trap] S-mode ecall returned\n");

    timer_demo_start();
    while (timer_demo_ticks() < 3) {
    }
    KASSERT(timer_demo_ticks() == 3);
    uart_puts("[timer] received 3 supervisor interrupts\n");

    uart_puts("[boot] assertions passed; entering idle\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}