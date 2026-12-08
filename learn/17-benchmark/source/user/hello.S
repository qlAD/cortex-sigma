#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

.Lwait_armed:
    ld      t0, USER_MUTEX_ARMED_OFFSET(s2)
    beqz    t0, .Lwait_armed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    li      t0, -ABI_EPERM
    bne     a0, t0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed
    ld      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      t1, 42
    bne     t0, t1, .Lfailed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed

#if CORTEX_FILE_DEMO
    li      a0, 1
    call    user_file_test
    bnez    a0, .Lexit
#endif

    lla     s0, .Lobserved
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

.Lthread_a:
    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    li      t0, -ABI_EDEADLK
    bne     a0, t0, .Lfailed

    li      t0, 1
    sd      t0, USER_MUTEX_ARMED_OFFSET(s2)
.Lwait_blocked:
    ld      t0, USER_MUTEX_WAITING_OFFSET(s2)
    beqz    t0, .Lwait_blocked

    li      t0, 42
    sd      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed
#if CORTEX_PAGING_DEMO
    call    user_paging_test
    bnez    a0, .Lfailed
#endif
#if CORTEX_FILE_DEMO
    li      a0, 0
    call    user_file_test
    bnez    a0, .Lexit
#endif
#if CORTEX_PAGING_DEMO
    lla     s0, .Lpaged
    j       .Lprint
#endif

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang
    .size _user_start, . - _user_start

    .section .rodata.user, "a", @progbits
.Lobserved:
    .asciz  "[user] B woke with ownership and read 42\n"
#if CORTEX_PAGING_DEMO
.Lpaged:
    .asciz  "[user] all anonymous words verified after paging\n"
#endif
