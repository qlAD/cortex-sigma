#include "uart.h"

enum {
    UART0_BASE = 0x10000000u,
    UART_THR = 0,
    UART_IER = 1,
    UART_DLL = 0,
    UART_DLM = 1,
    UART_FCR = 2,
    UART_LCR = 3,
    UART_LSR = 5,
};

enum {
    UART_LCR_8N1 = 0x03,
    UART_LCR_DLAB = 0x80,
    UART_FCR_ENABLE_CLEAR = 0x07,
    UART_LSR_THR_EMPTY = 1u << 5,
    UART_DIVISOR_115200 = 2,
};

static volatile unsigned char *const uart0 =
    (volatile unsigned char *)UART0_BASE;

void uart_init(void)
{
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_IER] = 0;
    uart0[UART_LCR] = UART_LCR_DLAB | UART_LCR_8N1;
    uart0[UART_DLL] = UART_DIVISOR_115200;
    uart0[UART_DLM] = 0;
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_FCR] = UART_FCR_ENABLE_CLEAR;
}

void uart_putc(char ch)
{
    while ((uart0[UART_LSR] & UART_LSR_THR_EMPTY) == 0) {
    }
    uart0[UART_THR] = (unsigned char)ch;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text++);
    }
}

int uart_getc(void)
{
    if ((uart0[UART_LSR] & 1u) == 0) {
        return -1;
    }
    return uart0[UART_THR];
}
