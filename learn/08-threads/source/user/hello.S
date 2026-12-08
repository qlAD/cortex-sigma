#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    addi    sp, sp, -16
    sd      s0, 0(sp)
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      s3, 1
    jal     ra, .Lpublish
    jal     ra, .Lyield
    li      s3, 2
    jal     ra, .Lpublish
    j       .Lsuccess

.Lthread_a:
    li      s3, 0
    jal     ra, .Lpublish
    jal     ra, .Lyield
    ld      t0, 0(s2)
    li      t1, 2
    bne     t0, t1, .Lfailed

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

.Lpublish:
    ld      t0, 0(s2)
    bne     t0, s3, .Lfailed
    addi    t0, t0, 1
    sd      t0, 0(s2)
    addi    s3, t0, '0'

    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s3
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret

.Lyield:
    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed
    ret
    .size _user_start, . - _user_start