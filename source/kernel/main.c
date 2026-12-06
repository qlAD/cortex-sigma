#include "boot.h"
#include "../drivers/uart.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}