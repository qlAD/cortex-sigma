<a id="lab-ch08"></a>

## 第 8 章　共享地址空间线程与引用计数

> **动手入口：** [本章源码](../../../course/lessons/08-threads) · [手动验收](#verify-ch08) · 自动验收 `python3 -m tools.course verify 08`。先想一想：共享根页表，但不共享现场，会发生什么？

第七章的两个进程各有一张根页表。本章让两个用户线程共享**同一张根页表和同一份数据**，同时保留各自的用户栈、寄存器和返回地址。线程 A 先退出，线程 B 必须还能继续使用共享数据。只有最后一个线程退出时，内核才回收共享地址空间。

### 8.1　确定共享范围

```bash
mkdir -p evidence/ch08
```

| 对象                         | 归属                   | 释放时机                   |
| ---------------------------- | ---------------------- | -------------------------- |
| 根页表、用户代码、共享数据页 | 两个线程共享的地址空间 | 最后一个线程退出           |
| 用户栈页                     | 各线程自己的栈         | 对应线程退出               |
| 寄存器、用户 SP 和恢复 PC    | 各线程自己的上下文     | 退出后该上下文不再参与调度 |

本章由内核在启动时创建两个线程，继续沿用 ABI v0 已有的 `putchar`、`yield` 和 `exit`。调度仍是单 hart、主动让出，共享计数的读写中间没有系统调用。第 9 章引入抢占和多 hart 后，再处理并行访问。

### 8.2　把虚拟地址约定放到共享头文件

**新增 `source/abi/user_layout.h`**

```c
#ifndef CORTEX_ABI_USER_LAYOUT_H
#define CORTEX_ABI_USER_LAYOUT_H

#define USER_TEXT_VA     0x20000000
#define USER_STACK_A_VA  0x20002000
#define USER_SHARED_VA   0x20004000
#define USER_STACK_B_VA  0x20006000

#endif
```

代码页可读可执行，共享数据页与两个栈页可读可写。两个栈的正下方分别是未映射的 `0x20001000` 和 `0x20005000`。**两个线程可以访问同一地址空间内的所有用户映射**，各自使用栈只是为了保留独立的调用现场。

在 `source/mm/vm.h` 中删掉旧的 `USER_TEXT_VA`、`USER_STACK_VA` 定义，改为 `#include "../abi/user_layout.h"`。在 `vm_space_map_user` 声明之后加入：

```c
void vm_space_unmap_stack(unsigned long *root, unsigned long va);
```

在 `source/mm/vm.c` 的 `vm_space_map_user` 中，用下面两条断言替换原来的虚拟地址断言。保留其余地址检查和 `map_page` 调用。

```c
    KASSERT(va == USER_TEXT_VA || va == USER_SHARED_VA ||
            va == USER_STACK_A_VA || va == USER_STACK_B_VA);
    KASSERT((executable != 0) == (va == USER_TEXT_VA));
```

在 `vm_space_destroy` 之前加入栈页撤销函数。该函数处理本章位于同一低地址第 0 级页表中的两个栈。

```c
void vm_space_unmap_stack(unsigned long *root, unsigned long va)
{
    KASSERT(root != 0 && root != kernel_root);
    KASSERT(va == USER_STACK_A_VA || va == USER_STACK_B_VA);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned long branch = low[(va >> 21) & 0x1ffu];
    KASSERT((branch & PTE_V) != 0);

    unsigned long *leaves = (unsigned long *)pa_from_pte(branch);
    unsigned long *leaf = &leaves[(va >> 12) & 0x1ffu];
    unsigned long entry = *leaf;
    KASSERT((entry & (PTE_V | PTE_U | PTE_W)) == (PTE_V | PTE_U | PTE_W));

    *leaf = 0;
    if (root == active_root) {
        __asm__ volatile ("sfence.vma %0, zero" :: "r"(va) : "memory");
    }
    page_free((void *)pa_from_pte(entry));
}
```

撤销当前地址空间里的栈映射时，先清 PTE，再刷新该虚拟地址的转换，最后归还物理页。地址空间暂未激活时，下一次 `vm_activate` 会执行全量刷新。保留第七章 `vm_space_destroy` 中的 `released == 2` 检查。现在它对应最后剩下的代码页和共享数据页，两个栈必须已经分别归还。 [RISC-V S 态地址转换规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

### 8.3　线程持有地址空间引用

用以下内容替换 `source/kernel/user.c`。一个 `address_space` 拥有根页表，每个线程完成栈和上下文初始化后持有一个引用。退出时先撤销自己的栈页，再归还引用。只有引用计数归零的那次退出会切回内核页表并销毁共享页表。

```c
#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { THREAD_COUNT = 2 };
enum thread_state { READY, RUNNING, EXITED };

struct address_space {
    unsigned long *root;
    unsigned int refs;
};

struct thread {
    struct trap_frame frame;
    unsigned long pc;
    unsigned long stack_va;
    struct address_space *space;
    unsigned int id;
    enum thread_state state;
};

static struct address_space shared_space;
static struct thread threads[THREAD_COUNT];
static struct thread *current;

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
    thread->space = space;
    thread->state = READY;
    ++space->refs;
}

static unsigned int space_put(struct address_space *space)
{
    KASSERT(space->root != 0 && space->refs > 0);
    --space->refs;

    if (space->refs == 0) {
        unsigned long *released = space->root;
        vm_activate(0);
        vm_space_destroy(released);
        space->root = 0;

        void *probe = page_alloc();
        KASSERT(probe == released);
        page_free(probe);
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

static unsigned long finish(struct trap_frame *frame, unsigned int status)
{
    static const char hex[] = "0123456789abcdef";
    struct address_space *space = current->space;
    KASSERT(space != 0);

    current->state = EXITED;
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
    uart_puts("[thread] shared address space reclaimed\n");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

_Noreturn void user_run(void)
{
    space_init(&shared_space);
    thread_init(&threads[0], &shared_space, 0, USER_STACK_A_VA);
    thread_init(&threads[1], &shared_space, 1, USER_STACK_B_VA);
    KASSERT(shared_space.refs == THREAD_COUNT);
    __asm__ volatile ("fence.i" ::: "memory");

    current = &threads[0];
    current->state = RUNNING;
    vm_activate(current->space->root);
    uart_puts("[thread] shared address space ready; refs=2\n");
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
```

`resume` 仍调用 `vm_activate`，但传入的根页表在两个线程间相同。真正发生切换的是已保存的 PC、SP 和整数寄存器。退出时使用的是从第六章起就有的内核栈交换，因而可以在 S 态撤销当前线程自己的用户栈。

### 8.4　让两个线程读写同一变量

用下面内容替换 `source/user/hello.S`。A 先把计数写成 1，B 看到 1 后写成 2。A 被恢复时看到 2，随后退出。B 在 A 已经退出后再次通过同一虚拟地址读取 2 并写成 3。两次让出之后，各线程还会检查自己栈里的字母。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    addi    sp, sp, -16
    sd      s0, 0(sp)
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      s3, 1
    jal     ra, .Lpublish
    jal     ra, .Lyield
    li      s3, 2
    jal     ra, .Lpublish
    j       .Lsuccess

.Lthread_a:
    li      s3, 0
    jal     ra, .Lpublish
    jal     ra, .Lyield
    ld      t0, 0(s2)
    li      t1, 2
    bne     t0, t1, .Lfailed

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lpublish:
    ld      t0, 0(s2)
    bne     t0, s3, .Lfailed
    addi    t0, t0, 1
    sd      t0, 0(s2)
    addi    s3, t0, '0'

    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s3
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret

.Lyield:
    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

在 `source/Makefile` 中给 `vm.o`、`user.o` 和 `hello.o` 的依赖列表都加上 `abi/user_layout.h`，放在 `| $(BUILD)` 之前。其他构建规则沿用第七章。

<a id="verify-ch08"></a>

### 8.5　用串口与 GDB 验证共享和释放顺序

**动手练习：** 如果 A 释放的是整个根而非自己的栈，指出 B 最早在哪一步会失败。B 恢复时陷阱或最后引用数不为零，优先查资源生命周期，而不是打印字串。

```bash
make -C source BUILD=../build/ch08 qemu 2>&1 | tee evidence/ch08/serial.log
```

预期看到如下输出。看到最后一行后按 **Ctrl+A**、**X** 退出。

```text
[thread] shared address space ready; refs=2
A1
B2
[thread] exit A status=0x00 refs=1
B3
[thread] exit B status=0x00 refs=0
[thread] shared address space reclaimed
```

两个终端分别运行 `make -C source BUILD=../build/ch08 qemu-gdb` 和 `gdb-multiarch -q build/ch08/kernel.elf`。在 GDB 中录制两次主动让出和最后一次释放：

```gdb
set logging file evidence/ch08/gdb-threads.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
hbreak *vm_space_destroy
continue
p shared_space.refs
p/x $satp
detach
set logging enabled off
quit
```

| 检查项           | 通过标准                                                                                  | 优先排查                                           |
| ---------------- | ----------------------------------------------------------------------------------------- | -------------------------------------------------- |
| 共享页表、独立栈 | 两次 `yield` 的 `satp` 相同，SP 分别是 `0x20002ff0` 和 `0x20006ff0`，引用数都为 2 | 是否给两个线程传入了同一个地址空间，栈基址是否不同 |
| A 退出后 B 继续  | A 退出时输出 `refs=1`，随后 B 输出 `B3`                                               | A 退出是否只撤销自身的栈，计数是否只减一次         |
| 最后释放         | GDB 进入 `vm_space_destroy` 时引用数为零，`satp` 已切回内核根表                       | `space_put` 的释放条件、切根和撤销映射顺序       |

脱离 GDB 后，等待串口显示回收结果，再退出 QEMU。

本章示例在 QEMU 10.2.1 上实测通过。两个线程让出时 `satp` 相同而用户 SP 不同。A 退出时引用数为 1，B 随后写出 `B3`；最后进入 `vm_space_destroy` 时引用数为 0，`satp` 已与两个线程让出时的值不同。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

