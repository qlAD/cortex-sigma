#ifndef CORTEX_SELFTEST_SELFTEST_H
#define CORTEX_SELFTEST_SELFTEST_H

void trap_test_run(void);
void page_test_run(void);
void disk_test_run(void);
void filesystem_test_run(void);

void selftest_run_trap(void);
void selftest_run_memory(void);
void selftest_run_storage(int filesystem);

#endif
