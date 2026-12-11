#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

#define USER_TEXT_VA  0x20000000ul
#define USER_STACK_VA 0x20002000ul

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top);

_Noreturn void user_run(void)
{
    unsigned char *text = page_alloc();
    void *stack = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;

    KASSERT(text != 0 && stack != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);
    for (unsigned long i = 0; i < size; ++i) {
        text[i] = user_image_start[i];
    }

    vm_map_user_page(USER_TEXT_VA, text, 1);
    vm_map_user_page(USER_STACK_VA, stack, 0);
    __asm__ volatile ("fence.i" ::: "memory");

    uart_puts("[user] entering U-mode\n");
    user_enter(USER_TEXT_VA, USER_STACK_VA + PAGE_SIZE);
}

void user_syscall(struct trap_frame *frame)
{
    static const char hex[] = "0123456789abcdef";
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return;

    case ABI_SYS_EXIT:
        uart_puts("[user] exit status=0x");
        uart_putc(hex[value >> 4]);
        uart_putc(hex[value & 0xfu]);
        uart_puts("\n");
        for (;;) {
            __asm__ volatile ("wfi");
        }

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return;
    }
}