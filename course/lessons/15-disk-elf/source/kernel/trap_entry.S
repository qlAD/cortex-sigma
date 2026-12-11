.section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    csrrw   sp, sscratch, sp
    bnez    sp, .Lfrom_user
    csrrw   sp, sscratch, sp
    addi    sp, sp, -256
    sd      t0,   8(sp)
    sd      zero, 128(sp)
    sd      zero, 136(sp)
    j       .Lsave

.Lfrom_user:
    addi    sp, sp, -256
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

    sd      s0, 144(sp)
    sd      s1, 152(sp)
    sd      s2, 160(sp)
    sd      s3, 168(sp)
    sd      s4, 176(sp)
    sd      s5, 184(sp)
    sd      s6, 192(sp)
    sd      s7, 200(sp)
    sd      s8, 208(sp)
    sd      s9, 216(sp)
    sd      s10, 224(sp)
    sd      s11, 232(sp)
    sd      gp,  240(sp)
    sd      tp,  248(sp)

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

    ld      s0, 144(sp)
    ld      s1, 152(sp)
    ld      s2, 160(sp)
    ld      s3, 168(sp)
    ld      s4, 176(sp)
    ld      s5, 184(sp)
    ld      s6, 192(sp)
    ld      s7, 200(sp)
    ld      s8, 208(sp)
    ld      s9, 216(sp)
    ld      s10, 224(sp)
    ld      s11, 232(sp)
    ld      gp,  240(sp)
    ld      tp,  248(sp)

    ld      t0, 136(sp)
    beqz    t0, .Lreturn_supervisor

    ld      t0, 128(sp)
    csrw    sscratch, t0
    ld      t0,   8(sp)
    addi    sp, sp, 256
    csrrw   sp, sscratch, sp
    sret

.Lreturn_supervisor:
    ld      t0,   8(sp)
    addi    sp, sp, 256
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
    mv      a0, a2

    .irp reg, ra,gp,tp,t0,t1,t2,t3,t4,t5,t6,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,a1,a2,a3,a4,a5,a6,a7
    li      \reg, 0
    .endr
    sret
    .size user_enter, . - user_enter

    .globl shell_enter
    .type shell_enter, @function
shell_enter:
    addi    sp, sp, -128
    sd      ra,   0(sp)
    sd      s0,   8(sp)
    sd      s1,  16(sp)
    sd      s2,  24(sp)
    sd      s3,  32(sp)
    sd      s4,  40(sp)
    sd      s5,  48(sp)
    sd      s6,  56(sp)
    sd      s7,  64(sp)
    sd      s8,  72(sp)
    sd      s9,  80(sp)
    sd      s10, 88(sp)
    sd      s11, 96(sp)
    sd      gp, 104(sp)
    sd      tp, 112(sp)
    li      a2, 0
    tail    user_enter
    .size shell_enter, . - shell_enter

    .globl shell_user_return
    .type shell_user_return, @function
shell_user_return:
    ld      ra,   0(sp)
    ld      s0,   8(sp)
    ld      s1,  16(sp)
    ld      s2,  24(sp)
    ld      s3,  32(sp)
    ld      s4,  40(sp)
    ld      s5,  48(sp)
    ld      s6,  56(sp)
    ld      s7,  64(sp)
    ld      s8,  72(sp)
    ld      s9,  80(sp)
    ld      s10, 88(sp)
    ld      s11, 96(sp)
    ld      gp, 104(sp)
    ld      tp, 112(sp)
    addi    sp, sp, 128
    ret
    .size shell_user_return, . - shell_user_return
