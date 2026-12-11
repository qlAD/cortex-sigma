#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl user_paging_test
    .type user_paging_test, @function
user_paging_test:
#if CORTEX_PAGING_FAULT_TEST == 1
    li      t0, USER_ANON_END
    ld      t1, 0(t0)           # First byte beyond the managed window.
    j       .Lbad
#elif CORTEX_PAGING_FAULT_TEST == 2
    li      t0, USER_ANON_VA
    sd      zero, 0(t0)         # Map the anonymous page RW first.
    jr      t0                 # It must still fault on instruction fetch.
#else
    li      t0, USER_ANON_VA
    sd      zero, 0(t0)         # Exercise a cold store fault as well as loads.
    li      t1, USER_ANON_PAGES
    li      t2, USER_PAGE_BYTES
    li      t3, 1
.Lfill_page:
    slli    t4, t3, 32
    add     t5, t0, t2
.Lfill_word:
    ld      t6, 0(t0)
    bnez    t6, .Lbad           # Demand-zero, even when recycling an old frame.
    addi    t4, t4, 1
    sd      t4, 0(t0)
    addi    t0, t0, 8
    bltu    t0, t5, .Lfill_word
    li      t4, 4
    bne     t3, t4, .Lnext_fill
    # The first eviction cleared page 1's A bit. Touch it before the next scan.
    li      t4, USER_ANON_VA + USER_PAGE_BYTES
    ld      t5, 0(t4)
    li      t6, 0x200000001
    bne     t5, t6, .Lbad
.Lnext_fill:
    addi    t3, t3, 1
    addi    t1, t1, -1
    bnez    t1, .Lfill_page

    li      t0, USER_ANON_VA
    li      t1, USER_ANON_PAGES
    li      t3, 1
.Lcheck_page:
    slli    t4, t3, 32
    add     t5, t0, t2
.Lcheck_word:
    addi    t4, t4, 1
    ld      t6, 0(t0)
    bne     t6, t4, .Lbad
    addi    t0, t0, 8
    bltu    t0, t5, .Lcheck_word
    addi    t3, t3, 1
    addi    t1, t1, -1
    bnez    t1, .Lcheck_page

    li      a0, 0
    ret
#endif
.Lbad:
    li      a0, 1
    ret
    .size user_paging_test, . - user_paging_test
