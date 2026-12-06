#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    sp, sp, -16
    li      t0, 0x5a
    sd      t0, 0(sp)

    li      a7, 127
    ecall
    li      t1, -ABI_ENOSYS
    bne     a0, t1, .Lfailed
    ld      t1, 0(sp)
    bne     t0, t1, .Lfailed
    addi    sp, sp, 16

    lla     s0, .Lmessage
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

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
.Lmessage:
    .asciz  "[user] hello; ABI v0 self-test passed\n"