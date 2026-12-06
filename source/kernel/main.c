#include "boot.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;

    for (;;) {
        __asm__ volatile ("wfi");
    }
}