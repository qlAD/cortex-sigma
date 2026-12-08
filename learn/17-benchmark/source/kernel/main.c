#include "boot.h"
#include "panic.h"
#include "../drivers/uart.h"
#include "trap.h"
#include "shell.h"
#include "smp.h"
#include "../mm/page.h"
#include "../mm/vm.h"
#include "user.h"
#include "../drivers/virtio_blk.h"
#include "disk_test.h"
#include "fs_test.h"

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

    virtio_blk_init();
#if CORTEX_SHELL_DEMO
    smp_start();
    shell_run();
#else
#if CORTEX_FS_DEMO
    fs_self_test();
#else
    disk_self_test();
#endif
    smp_start();
    user_run();
#endif
}