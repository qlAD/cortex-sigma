#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s1, '1'
    addi    sp, sp, -16
    sd      s0, 0(sp)

.Lround:
    mv      a0, s0
    jal     ra, .Lputchar
    mv      a0, s1
    jal     ra, .Lputchar
    li      a0, 10
    jal     ra, .Lputchar

    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed

    addi    s1, s1, 1
    li      t0, '3'
    blt     s1, t0, .Lround

    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lputchar:
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start