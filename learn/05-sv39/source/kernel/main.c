#include "boot.h"
#include "panic.h"
#include "../drivers/uart.h"
#include "trap.h"
#include "../mm/page.h"
#include "../mm/vm.h"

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

    page_init();
    page_self_test();
    uart_puts("[mm] page reuse and zeroing passed\n");

    vm_init();
    uart_puts("[vm] Sv39 enabled; alias read/write passed\n");

#if CORTEX_VM_FAULT_TEST
    uart_puts("[vm] probing unmapped address 0\n");
    __asm__ volatile ("ld zero, 0(zero)" ::: "memory");
    panic_at(__FILE__, __LINE__, "unmapped load returned");
#endif

    uart_puts("[boot] assertions passed; entering idle\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}