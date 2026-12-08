    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    t0, mhartid
    bnez    t0, m_park

    lla     sp, __stack_top
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lbss_done
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lbss_done:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park