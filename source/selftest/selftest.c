#include "selftest/selftest.h"
#include "drivers/uart.h"

void selftest_run_trap(void)
{
    trap_test_run();
    uart_puts("[trap] S-mode ecall returned\n");
}

void selftest_run_memory(void)
{
    page_test_run();
    uart_puts("[mm] page reuse and zeroing passed\n");
}

void selftest_run_storage(int filesystem)
{
    if (filesystem) {
        filesystem_test_run();
    } else {
        disk_test_run();
    }
}
