#ifndef CORTEX_KERNEL_BOOT_H
#define CORTEX_KERNEL_BOOT_H

#define BOOT_STAGE_S_READY 0x53324f4bu

extern volatile unsigned int boot_stage;

_Noreturn void s_main(void);

#endif