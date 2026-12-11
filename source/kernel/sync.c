#include "kernel/sync.h"
#include "kernel/panic.h"
#include "drivers/uart.h"

enum { HART_LIMIT = 3, ROUNDS = 2000 };

struct spinlock {
    unsigned int held;
};

static struct spinlock counter_lock;
static unsigned int atomic_counter;
static unsigned int protected_counter;
static unsigned int ready[HART_LIMIT];
static unsigned int done[HART_LIMIT];

static void spin_lock(struct spinlock *lock)
{
    while (__atomic_exchange_n(&lock->held, 1, __ATOMIC_ACQUIRE) != 0) {
        while (__atomic_load_n(&lock->held, __ATOMIC_RELAXED) != 0) {
        }
    }
}

static void spin_unlock(struct spinlock *lock)
{
    __atomic_store_n(&lock->held, 0, __ATOMIC_RELEASE);
}

void sync_hart_run(unsigned int hart, unsigned int participants)
{
    KASSERT(participants > 0 && participants <= HART_LIMIT);
    KASSERT(hart < participants);

    __atomic_store_n(&ready[hart], 1, __ATOMIC_RELEASE);
    for (unsigned int i = 0; i < participants; ++i) {
        while (__atomic_load_n(&ready[i], __ATOMIC_ACQUIRE) == 0) {
        }
    }

    for (unsigned int n = 0; n < ROUNDS; ++n) {
        __atomic_fetch_add(&atomic_counter, 1, __ATOMIC_RELAXED);

        spin_lock(&counter_lock);
        ++protected_counter;
        spin_unlock(&counter_lock);
    }
    __atomic_store_n(&done[hart], 1, __ATOMIC_RELEASE);
}

void sync_verify(unsigned int participants)
{
    for (unsigned int i = 0; i < participants; ++i) {
        while (__atomic_load_n(&done[i], __ATOMIC_ACQUIRE) == 0) {
        }
    }

    KASSERT(__atomic_load_n(&atomic_counter, __ATOMIC_RELAXED) ==
            participants * ROUNDS);
    KASSERT(protected_counter == participants * ROUNDS);
    uart_puts("[sync] atomic and spinlock counters match\n");
}
