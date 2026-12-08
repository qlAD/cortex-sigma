#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      t1, 1
.Lb_wait_1:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_1
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 2
    sd      t0, 0(s2)

    li      t1, 3
.Lb_wait_3:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_3
    li      s1, '2'
    jal     ra, .Lprint
    j       .Lsuccess

.Lthread_a:
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 1
    sd      t0, 0(s2)

    li      t1, 2
.La_wait_2:
    ld      t0, 0(s2)
    bne     t0, t1, .La_wait_2
    li      s1, '2'
    jal     ra, .Lprint
    li      t0, 3
    sd      t0, 0(s2)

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

.Lprint:
    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s1
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start