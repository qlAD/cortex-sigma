#include "kernel/panic.h"
#include "drivers/uart.h"

static void print_line_number(unsigned int line)
{
    char digits[10];
    unsigned int count = 0;

    do {
        digits[count++] = (char)('0' + line % 10u);
        line /= 10u;
    } while (line != 0u);

    while (count != 0u) {
        uart_putc(digits[--count]);
    }
}

_Noreturn void panic_at(const char *file, unsigned int line,
                        const char *condition)
{
    uart_puts("[panic] assertion failed: ");
    uart_puts(condition);
    uart_puts(" at ");
    uart_puts(file);
    uart_putc(':');
    print_line_number(line);
    uart_puts("\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}