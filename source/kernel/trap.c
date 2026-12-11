#include "kernel/trap.h"
#include "kernel/shell.h"
#include "kernel/panic.h"
#include "kernel/syscall.h"
#include "kernel/user_runtime.h"
#include "drivers/uart.h"

enum {
    CAUSE_U_ECALL  = 8,
    CAUSE_S_ECALL = 9,
    CAUSE_LOAD_PAGE_FAULT = 13,
    CAUSE_STORE_PAGE_FAULT = 15,
    CAUSE_S_TIMER = 5,
    SSTATUS_SIE = 1u << 1,
    SIE_STIE = 1u << 5,
    TIMER_INTERVAL = 1000000,
    PREEMPT_INTERVAL = 50000,
    TIMER_LIMIT = 3,
};

#define SCAUSE_INTERRUPT (1ul << 63)

extern void s_trap_entry(void);

static volatile unsigned int ecall_count;
static volatile unsigned int ticks;
static unsigned long timer_deadline;
static int user_timer;

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

static void arm_timer(unsigned long now)
{
    timer_deadline = now + (user_timer ? PREEMPT_INTERVAL : TIMER_INTERVAL);
    __asm__ volatile ("csrw 0x14d, %0" :: "r"(timer_deadline) : "memory");
}

void trap_init(void)
{
    __asm__ volatile ("csrw sscratch, zero" ::: "memory");
    __asm__ volatile ("csrw stvec, %0" :: "r"(s_trap_entry) : "memory");
}

unsigned int trap_supervisor_ecall_count(void)
{
    return ecall_count;
}

void timer_demo_start(void)
{
    arm_timer(read_time());
    __asm__ volatile ("csrs sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
    __asm__ volatile ("csrs sstatus, %0" :: "r"((unsigned long)SSTATUS_SIE) : "memory");
}

unsigned int timer_demo_ticks(void)
{
    return ticks;
}

void timer_user_start(void)
{
    __asm__ volatile ("csrci sstatus, 2" ::: "memory");
    user_timer = 1;
    arm_timer(read_time());
    __asm__ volatile ("csrs sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
}

void timer_user_stop(void)
{
    __asm__ volatile ("csrc sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
    user_timer = 0;
}

static void print_csr(const char *name, unsigned long value)
{
    static const char digits[] = "0123456789abcdef";

    uart_puts(name);
    uart_puts("0x");
    for (int shift = 60; shift >= 0; shift -= 4) {
        uart_putc(digits[(value >> shift) & 0xful]);
    }
    uart_puts("\n");
}

void s_trap_dispatch(struct trap_frame *frame)
{
    unsigned long cause;
    unsigned long pc;
    unsigned long value;
    __asm__ volatile ("csrr %0, scause" : "=r"(cause));
    __asm__ volatile ("csrr %0, sepc" : "=r"(pc));
    
    if (frame->from_user != 0 && shell_user_active()) {
        unsigned long resume_pc = shell_user_trap(frame, cause, pc);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }

    if (cause == CAUSE_U_ECALL && frame->from_user != 0) {
        unsigned long resume_pc = syscall_dispatch(frame, pc + 4);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }

    if (cause == CAUSE_S_ECALL) {
        ++ecall_count;
        __asm__ volatile ("csrw sepc, %0" :: "r"(pc + 4) : "memory");
        return;
    }

    if (cause == (SCAUSE_INTERRUPT | CAUSE_S_TIMER)) {
        unsigned long now = read_time();
        if (user_timer) {
            if (now >= timer_deadline) {
                arm_timer(now);

                if (frame->from_user != 0) {
                    unsigned long resume_pc = user_runtime_preempt(frame, pc);
                    __asm__ volatile ("csrw sepc, %0"
                                      :: "r"(resume_pc) : "memory");
                }
            }
            return;
        }

        if (now >= timer_deadline) {
            ++ticks;
            if (ticks == TIMER_LIMIT) {
                __asm__ volatile ("csrc sie, %0"
                                  :: "r"((unsigned long)SIE_STIE) : "memory");
            } else {
                arm_timer(now);
            }
        }
        return;
    }

    if (frame->from_user != 0 &&
        (cause == CAUSE_LOAD_PAGE_FAULT || cause == CAUSE_STORE_PAGE_FAULT)) {
        __asm__ volatile ("csrr %0, stval" : "=r"(value));
        if (user_runtime_page_fault(value)) {
            return; /* Retry the original instruction at sepc. */
        }
    }

    __asm__ volatile ("csrr %0, stval" : "=r"(value));
    print_csr("[trap] scause=", cause);
    print_csr("[trap] sepc=", pc);
    print_csr("[trap] stval=", value);
    panic_at(__FILE__, __LINE__, "unexpected S-mode trap");
}