    .section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    csrrw   sp, sscratch, sp
    bnez    sp, .Lfrom_user
    csrrw   sp, sscratch, sp
    addi    sp, sp, -144
    sd      t0,   8(sp)
    sd      zero, 128(sp)
    sd      zero, 136(sp)
    j       .Lsave

.Lfrom_user:
    addi    sp, sp, -144
    sd      t0,   8(sp)
    csrr    t0, sscratch
    sd      t0, 128(sp)
    li      t0, 1
    sd      t0, 136(sp)
    csrw    sscratch, zero

.Lsave:
    sd      ra,   0(sp)
    sd      t1,  16(sp)
    sd      t2,  24(sp)
    sd      t3,  32(sp)
    sd      t4,  40(sp)
    sd      t5,  48(sp)
    sd      t6,  56(sp)
    sd      a0,  64(sp)
    sd      a1,  72(sp)
    sd      a2,  80(sp)
    sd      a3,  88(sp)
    sd      a4,  96(sp)
    sd      a5, 104(sp)
    sd      a6, 112(sp)
    sd      a7, 120(sp)

    mv      a0, sp
    call    s_trap_dispatch

    ld      ra,   0(sp)
    ld      t1,  16(sp)
    ld      t2,  24(sp)
    ld      t3,  32(sp)
    ld      t4,  40(sp)
    ld      t5,  48(sp)
    ld      t6,  56(sp)
    ld      a0,  64(sp)
    ld      a1,  72(sp)
    ld      a2,  80(sp)
    ld      a3,  88(sp)
    ld      a4,  96(sp)
    ld      a5, 104(sp)
    ld      a6, 112(sp)
    ld      a7, 120(sp)
    ld      t0, 136(sp)
    beqz    t0, .Lreturn_supervisor

    ld      t0, 128(sp)
    csrw    sscratch, t0
    ld      t0,   8(sp)
    addi    sp, sp, 144
    csrrw   sp, sscratch, sp
    sret

.Lreturn_supervisor:
    ld      t0,   8(sp)
    addi    sp, sp, 144
    sret
    .size s_trap_entry, . - s_trap_entry

    .globl user_enter
    .type user_enter, @function
user_enter:
    csrci   sstatus, 2
    csrw    sepc, a0
    li      t0, ((1 << 8) | (1 << 5))
    csrc    sstatus, t0
    csrw    sscratch, sp
    mv      sp, a1

    .irp reg, ra,gp,tp,t0,t1,t2,t3,t4,t5,t6,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,a0,a1,a2,a3,a4,a5,a6,a7
    li      \reg, 0
    .endr
    sret
    .size user_enter, . - user_enter