#include "kernel/panic.h"
#include "kernel/shell.h"
#include "kernel/smp.h"
#include "kernel/trap.h"
#include "kernel/user_runtime.h"
#include "drivers/uart.h"
#include "drivers/virtio_blk.h"
#include "mm/address_space.h"
#include "mm/page_allocator.h"
#include "selftest/selftest.h"

#define BOOT_STAGE_S_READY 0x53324f4bu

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
    selftest_run_trap();

    timer_demo_start();
    while (timer_demo_ticks() < 3) {
    }
    KASSERT(timer_demo_ticks() == 3);
    uart_puts("[timer] received 3 supervisor interrupts\n");

    page_init();
    selftest_run_memory();

    vm_init();
    uart_puts("[vm] Sv39 enabled; alias read/write passed\n");

#if CORTEX_VM_FAULT_TEST
    uart_puts("[vm] probing unmapped address 0\n");
    __asm__ volatile ("ld zero, 0(zero)" ::: "memory");
    panic_at(__FILE__, __LINE__, "unmapped load returned");
#endif

    virtio_blk_init();
#if CORTEX_SHELL_DEMO
    smp_start();
    shell_run();
#else
    selftest_run_storage(CORTEX_FS_DEMO);
    smp_start();
    user_runtime_run();
#endif
}
