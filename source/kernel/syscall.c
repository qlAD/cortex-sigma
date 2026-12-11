#include "kernel/syscall.h"
#include "kernel/trap.h"
#include "kernel/user_runtime.h"
#include "abi/syscall.h"
#include "drivers/uart.h"

unsigned long syscall_dispatch(struct trap_frame *frame, unsigned long next_pc)
{
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return next_pc;

    case ABI_SYS_YIELD:
        return user_runtime_yield(frame, next_pc);

    case ABI_SYS_EXIT:
        return user_runtime_exit(frame, value);

    case ABI_SYS_MUTEX_LOCK:
        return user_runtime_mutex_lock(frame, next_pc);

    case ABI_SYS_MUTEX_UNLOCK:
        return user_runtime_mutex_unlock(frame, next_pc);

    case ABI_SYS_OPEN:
    case ABI_SYS_READ:
    case ABI_SYS_WRITE:
    case ABI_SYS_CLOSE:
        frame->a[0] = (unsigned long)user_runtime_file_syscall(frame->a[7], frame->a);
        return next_pc;

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return next_pc;
    }
}
