#include "user.h"
#include "file_syscall.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../fs/fs.h"
#include "../mm/page.h"
#include "../mm/swap.h"
#include "../mm/vm.h"

enum { THREAD_COUNT = 2, DEMO_OWNER = 1000, DEMO_VISITOR = 1001 };
enum thread_state { READY, RUNNING, BLOCKED, EXITED };

struct address_space {
    unsigned long *root;
    unsigned int refs;
#if CORTEX_PAGING_DEMO
    struct vm_pager pager;
#endif
};

struct thread {
    struct trap_frame frame;
    unsigned long pc;
    unsigned long stack_va;
    struct address_space *space;
    struct file_table files;
    unsigned int id;
    enum thread_state state;
};

static struct address_space shared_space;
static struct thread threads[THREAD_COUNT];
static struct thread *current;
static struct thread *mutex_owner;
static struct thread *mutex_waiter;
static volatile unsigned long *mutex_demo_waiting;

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top,
                                 unsigned long id);

static void space_init(struct address_space *space)
{
    unsigned char *code = page_alloc();
    void *data = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;
    KASSERT(code != 0 && data != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);

    for (unsigned long i = 0; i < size; ++i) {
        code[i] = user_image_start[i];
    }

    space->root = vm_space_create();
    vm_space_map_user(space->root, USER_TEXT_VA, code, 1);
    vm_space_map_user(space->root, USER_SHARED_VA, data, 0);
    mutex_demo_waiting = (volatile unsigned long *)
                         ((unsigned char *)data + USER_MUTEX_WAITING_OFFSET);
}

static void thread_init(struct thread *thread, struct address_space *space,
                        unsigned int id, unsigned long stack_va)
{
    void *stack = page_alloc();
    KASSERT(stack != 0 && space->root != 0);
    KASSERT(space->refs < THREAD_COUNT);
    vm_space_map_user(space->root, stack_va, stack, 0);

    thread->pc = USER_TEXT_VA;
    thread->stack_va = stack_va;
    thread->frame.a[0] = id;
    thread->frame.user_sp = stack_va + PAGE_SIZE;
    thread->frame.from_user = 1;
    thread->id = id;
    thread->files.uid = id == 0 ? DEMO_OWNER : DEMO_VISITOR;
    thread->space = space;
    thread->state = READY;
    ++space->refs;
}

#if CORTEX_PAGING_DEMO
static unsigned long user_page_baseline;

static void print_count(const char *label, unsigned int value)
{
    char digits[10];
    unsigned int count = 0;
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);
    uart_puts(label);
    while (count != 0) {
        uart_putc(digits[--count]);
    }
}

static void report_paging(const struct vm_pager *pager)
{
    KASSERT(pager->zero_faults == USER_ANON_PAGES);
    KASSERT(pager->swap_outs > pager->swap_ins && pager->swap_ins > 0);
    KASSERT(pager->second_chances > 0 && pager->peak == VM_ANON_RESIDENT_LIMIT);
    KASSERT(pager->resident == VM_ANON_RESIDENT_LIMIT);
    KASSERT(swap_slots_used() == pager->swap_outs - pager->swap_ins);
    KASSERT(swap_slots_used() + pager->resident == USER_ANON_PAGES);

    print_count("[paging] zero=", pager->zero_faults);
    print_count(" in=", pager->swap_ins);
    print_count(" out=", pager->swap_outs);
    print_count(" peak=", pager->peak);
    print_count(" second-chance=", pager->second_chances);
    print_count(" access-faults=", pager->access_faults);
    uart_puts("\n");
}
#endif

static unsigned int space_put(struct address_space *space)
{
    KASSERT(space->root != 0 && space->refs > 0);
    --space->refs;

    if (space->refs == 0) {
        unsigned long *released = space->root;
        vm_activate(0);
#if CORTEX_PAGING_DEMO
        report_paging(&space->pager);
        vm_pager_destroy(released, &space->pager);
        KASSERT(swap_slots_used() == 0);
#endif
        vm_space_destroy(released);
        space->root = 0;

        void *probe = page_alloc();
        KASSERT(probe == released);
        page_free(probe);
#if CORTEX_PAGING_DEMO
        KASSERT(page_allocated_count() == user_page_baseline);
        uart_puts("[paging] resident=0 slots=0; physical pages returned\n");
#endif
    }
    return space->refs;
}

static void copy_frame(struct trap_frame *destination,
                       const struct trap_frame *source)
{
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;

    for (unsigned long i = 0; i < sizeof(*source); ++i) {
        out[i] = in[i];
    }
}

static struct thread *pick_next(void)
{
    for (unsigned int distance = 1; distance <= THREAD_COUNT; ++distance) {
        struct thread *candidate =
            &threads[(current->id + distance) % THREAD_COUNT];
        if (candidate->state == READY) {
            return candidate;
        }
    }
    return 0;
}

static unsigned long resume(struct trap_frame *frame, struct thread *next)
{
    KASSERT(next != 0 && next->space != 0);

    current = next;
    next->state = RUNNING;
    vm_activate(next->space->root);
    copy_frame(frame, &next->frame);
    return next->pc;
}

int user_page_fault(unsigned long addr)
{
#if CORTEX_PAGING_DEMO
    if (current != 0 && current->state == RUNNING) {
        struct address_space *space = current->space;
        KASSERT(space != 0);
        return vm_pager_fault(space->root, &space->pager, addr);
    }
#else
    (void)addr;
#endif
    return 0;
}

unsigned long user_preempt(struct trap_frame *frame, unsigned long pc)
{
    copy_frame(&current->frame, frame);
    current->pc = pc;
    current->state = READY;
    return resume(frame, pick_next());
}

static unsigned long mutex_lock(struct trap_frame *frame, unsigned long next_pc)
{
    if (mutex_owner == 0) {
        mutex_owner = current;
        frame->a[0] = 0;
        uart_puts("[mutex] acquired ");
        uart_putc((char)('A' + current->id));
        uart_puts("\n");
        return next_pc;
    }

    if (mutex_owner == current) {
        frame->a[0] = (unsigned long)-ABI_EDEADLK;
        return next_pc;
    }

    KASSERT(mutex_waiter == 0);
    frame->a[0] = 0;
    copy_frame(&current->frame, frame);
    current->pc = next_pc;
    current->state = BLOCKED;
    mutex_waiter = current;
    *mutex_demo_waiting = 1;

    uart_puts("[mutex] blocked ");
    uart_putc((char)('A' + current->id));
    uart_puts("\n");
    return resume(frame, pick_next());
}

static void mutex_release(void)
{
    struct thread *previous = mutex_owner;
    KASSERT(previous != 0);

    if (mutex_waiter == 0) {
        mutex_owner = 0;
        return;
    }

    struct thread *next = mutex_waiter;
    KASSERT(next->state == BLOCKED);
    mutex_owner = next;
    mutex_waiter = 0;
    next->state = READY;

    uart_puts("[mutex] handoff ");
    uart_putc((char)('A' + previous->id));
    uart_puts(" -> ");
    uart_putc((char)('A' + next->id));
    uart_puts("\n");
}

static unsigned long mutex_unlock(struct trap_frame *frame, unsigned long next_pc)
{
    if (mutex_owner != current) {
        frame->a[0] = (unsigned long)-ABI_EPERM;
        return next_pc;
    }

    mutex_release();
    frame->a[0] = 0;
    return next_pc;
}

static unsigned long finish(struct trap_frame *frame, unsigned int status)
{
#if CORTEX_PAGING_DEMO
    if (current->id == 0 && status == 0) {
        uart_puts("[paging] user data verified\n");
    }
#endif
    static const char hex[] = "0123456789abcdef";
    struct address_space *space = current->space;
    KASSERT(space != 0);
    KASSERT(mutex_waiter != current);
    if (mutex_owner == current) {
        mutex_release();
    }

    current->state = EXITED;
    file_close_all(&current->files);
    vm_space_unmap_stack(space->root, current->stack_va);
    current->space = 0;
    unsigned int remaining = space_put(space);

    uart_puts("[thread] exit ");
    uart_putc((char)('A' + current->id));
    uart_puts(" status=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 0xfu]);
    uart_puts(" refs=");
    uart_putc((char)('0' + remaining));
    uart_puts("\n");

    struct thread *next = pick_next();
    if (next != 0) {
        return resume(frame, next);
    }

    KASSERT(shared_space.refs == 0 && shared_space.root == 0);
    KASSERT(mutex_owner == 0 && mutex_waiter == 0);
    mutex_demo_waiting = 0;
    timer_user_stop();
    uart_puts("[thread] shared address space reclaimed\n");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

#if CORTEX_FILE_DEMO
static void prepare_file_demo(void)
{
    struct fs_info info;
    int status = fs_stat("roundtrip.bin", &info);
    if (status == FS_ERR_NOT_FOUND) {
        KASSERT(fs_create("roundtrip.bin", DEMO_OWNER, 0600) == FS_OK);
        uart_puts("[abi] created empty roundtrip.bin for the owner\n");
    } else {
        KASSERT(status == FS_OK && info.owner == DEMO_OWNER && info.mode == 0600);
    }
}
#endif

_Noreturn void user_run(void)
{
#if CORTEX_FILE_DEMO
    prepare_file_demo();
#endif
#if CORTEX_PAGING_DEMO
    user_page_baseline = page_allocated_count();
    KASSERT(swap_slots_used() == 0);
    print_count("[paging] anonymous window armed; resident budget=", VM_ANON_RESIDENT_LIMIT);
    uart_puts("\n");
#endif
    space_init(&shared_space);
    thread_init(&threads[0], &shared_space, 0, USER_STACK_A_VA);
    thread_init(&threads[1], &shared_space, 1, USER_STACK_B_VA);
    KASSERT(shared_space.refs == THREAD_COUNT);
    __asm__ volatile ("fence.i" ::: "memory");

    current = &threads[0];
    current->state = RUNNING;
    vm_activate(current->space->root);
    uart_puts("[thread] shared address space ready; refs=2\n");
    timer_user_start();
    user_enter(current->pc, current->frame.user_sp, current->id);
}

unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc)
{
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return next_pc;

    case ABI_SYS_YIELD:
        frame->a[0] = 0;
        return user_preempt(frame, next_pc);

    case ABI_SYS_EXIT:
        return finish(frame, value);

    case ABI_SYS_MUTEX_LOCK:
        return mutex_lock(frame, next_pc);

    case ABI_SYS_MUTEX_UNLOCK:
        return mutex_unlock(frame, next_pc);

    case ABI_SYS_OPEN:
    case ABI_SYS_READ:
    case ABI_SYS_WRITE:
    case ABI_SYS_CLOSE: {
        struct address_space *space = current->space;
        struct vm_pager *pager = 0;
#if CORTEX_PAGING_DEMO
        pager = &space->pager;
#endif
        frame->a[0] = (unsigned long)file_syscall(&current->files, space->root, pager,
                                                 frame->a[7], frame->a);
        return next_pc;
    }

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return next_pc;
    }
}