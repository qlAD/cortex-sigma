.equ MSTATUS_MPP_MASK, (3 << 11)
    .equ MSTATUS_MPP_S,    (1 << 11)
    .equ MSTATUS_MPIE,     (1 << 7)
    .equ MSTATUS_SIE,      (1 << 1)
    .equ PMP_TOR_RWX,      0x0f

    .section .text, "ax", @progbits
    .balign 4
    .globl m_start
    .type m_start, @function
m_start:
    csrw    satp, zero

    li      t0, ((1 << 8) | (1 << 9) | (1 << 12) | (1 << 13) | (1 << 15))
    csrw    medeleg, t0

    li      t0, (1 << 5)
    csrw    mideleg, t0

    li      t0, (1 << 1)
    csrs    mcounteren, t0

    li      t0, 0x8000000000000000
    csrs    menvcfg, t0

    li      t0, -1
    csrw    pmpaddr0, t0
    li      t0, PMP_TOR_RWX
    csrw    pmpcfg0, t0

    csrr    t0, mstatus
    li      t1, (MSTATUS_MPP_MASK | MSTATUS_MPIE | MSTATUS_SIE)
    not     t1, t1
    and     t0, t0, t1
    li      t1, MSTATUS_MPP_S
    or      t0, t0, t1
    csrw    mstatus, t0

    beqz    a0, .Lprimary
    lla     t0, smp_secondary
    j       .Lenter_s
.Lprimary:
    lla     t0, s_main
.Lenter_s:
    csrw    mepc, t0
    mret
    .size m_start, . - m_start