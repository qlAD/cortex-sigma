#ifndef CORTEX_DRIVERS_UART_H
#define CORTEX_DRIVERS_UART_H

void uart_init(void);
void uart_putc(char ch);
void uart_puts(const char *text);

int uart_getc(void);

#endif