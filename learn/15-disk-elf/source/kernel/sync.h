#ifndef CORTEX_KERNEL_SYNC_H
#define CORTEX_KERNEL_SYNC_H

void sync_hart_run(unsigned int hart, unsigned int participants);
void sync_verify(unsigned int participants);

#endif
