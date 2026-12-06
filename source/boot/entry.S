.equ HART_LIMIT, 3
    .equ STACK_SHIFT, 12

    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    a0, mhartid
    li      t0, HART_LIMIT
    bgeu    a0, t0, m_park

    lla     sp, __boot_stack_base
    addi    t0, a0, 1
    slli    t0, t0, STACK_SHIFT
    add     sp, sp, t0

    bnez    a0, .Lstart_m
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lstart_m
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lstart_m:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park

    .section .data.boot, "aw", @progbits
    .balign 4
    .globl boot_ready
boot_ready:
    .word   0