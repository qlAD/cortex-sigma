#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { PROCESS_COUNT = 2 };
enum process_state { READY, RUNNING, EXITED };

struct process {
    struct trap_frame frame;
    unsigned long pc;
    unsigned long *root;
    unsigned int id;
    enum process_state state;
};

static struct process processes[PROCESS_COUNT];
static struct process *current;

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top,
                                 unsigned long id);

static void setup(struct process *process, unsigned int id)
{
    unsigned char *code = page_alloc();
    void *stack = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;
    KASSERT(code != 0 && stack != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);

    for (unsigned long i = 0; i < size; ++i) {
        code[i] = user_image_start[i];
    }

    process->root = vm_space_create();
    vm_space_map_user(process->root, USER_TEXT_VA, code, 1);
    vm_space_map_user(process->root, USER_STACK_VA, stack, 0);
    process->pc = USER_TEXT_VA;
    process->frame.a[0] = id;
    process->frame.user_sp = USER_STACK_VA + PAGE_SIZE;
    process->frame.from_user = 1;
    process->id = id;
    process->state = READY;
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

static struct process *pick_next(void)
{
    for (unsigned int distance = 1; distance <= PROCESS_COUNT; ++distance) {
        struct process *candidate =
            &processes[(current->id + distance) % PROCESS_COUNT];
        if (candidate->state == READY) {
            return candidate;
        }
    }
    return 0;
}

static unsigned long resume(struct trap_frame *frame, struct process *next)
{
    KASSERT(next != 0);
    current = next;
    next->state = RUNNING;
    vm_activate(next->root);
    copy_frame(frame, &next->frame);
    return next->pc;
}

static unsigned long finish(struct trap_frame *frame, unsigned int status)
{
    static const char hex[] = "0123456789abcdef";

    uart_puts("[proc] exit ");
    uart_putc((char)('A' + current->id));
    uart_puts(" status=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 0xfu]);
    uart_puts("\n");

    unsigned long *released = current->root;
    current->state = EXITED;
    vm_activate(0);
    vm_space_destroy(released);
    current->root = 0;

    struct process *next = pick_next();
    if (next != 0) {
        return resume(frame, next);
    }

    void *probe = page_alloc();
    KASSERT(probe == released);
    page_free(probe);
    uart_puts("[proc] both address spaces reclaimed\n");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

_Noreturn void user_run(void)
{
    for (unsigned int id = 0; id < PROCESS_COUNT; ++id) {
        setup(&processes[id], id);
    }
    __asm__ volatile ("fence.i" ::: "memory");

    current = &processes[0];
    current->state = RUNNING;
    vm_activate(current->root);
    uart_puts("[proc] two address spaces ready\n");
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
        copy_frame(&current->frame, frame);
        current->pc = next_pc;
        current->state = READY;
        return resume(frame, pick_next());

    case ABI_SYS_EXIT:
        return finish(frame, value);

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return next_pc;
    }
}