#include "../abi/syscall.h"
    .section .text.app, "ax", @progbits
    .globl _disk_start
_disk_start:
    lla     t0, initial
    ld      t1, 0(t0)
    li      t2, 42
    bne     t1, t2, .Lbad
    lla     t0, zeroed
    ld      t1, 0(t0)
    bnez    t1, .Lbad
    sd      t2, 0(t0)

    lla     s0, message
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lok
    li      a7, ABI_SYS_PUTCHAR
    ecall
    addi    s0, s0, 1
    j       .Lprint
.Lok:
    li      a0, 7
    j       .Lexit
.Lbad:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

    .section .rodata.app, "a", @progbits
message:
    .asciz  "[disk-app] data and bss OK\n"

    .section .data.app, "aw", @progbits
    .balign 8
initial:
    .dword 42

    .section .bss.app, "aw", @nobits
    .balign 8
zeroed:
    .zero 8
