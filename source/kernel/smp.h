#ifndef CORTEX_KERNEL_SMP_H
#define CORTEX_KERNEL_SMP_H

void smp_start(void);
_Noreturn void smp_secondary(unsigned long hart);

#endif