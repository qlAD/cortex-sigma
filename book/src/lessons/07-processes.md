# 第三篇　进程、线程、调度与同步

<a id="lab-ch07"></a>

## 第 7 章　地址空间、进程与上下文切换

> **动手入口：** [本章源码](../../../course/lessons/07-processes) · [手动验收](#verify-ch07) · 自动验收 `python3 -m tools.course verify 07`。先想一想：A 和 B 写着同一个虚拟栈地址，就真在用同一页吗？

第六章只能启动一次用户程序。本章让同一个 ELF 分别运行在进程 A 和进程 B 的地址空间中。两个进程使用相同的虚拟入口与栈顶，各自拥有不同的物理页。每次主动调用 `yield`，内核保存当前进程的寄存器和返回地址，再恢复下一个进程。

### 7.1　定义本章边界

```bash
mkdir -p evidence/ch07
```

| 对象     | 本章保存的内容                                           |
| -------- | -------------------------------------------------------- |
| 进程     | 编号、状态、根页表、用户寄存器和继续执行的 PC            |
| 地址空间 | 私有的根页表、用户代码及栈，共用内核映射                 |
| 调度     | 单 hart，`yield` 主动让出，`exit` 交给下一个就绪进程 |

本章切换的是**用户执行上下文和根页表**。调度在同一个 S 态内核栈上完成，内核调用链不会挂起。第 9 章会在 hart 0 的用户态陷阱返回路径上加入时钟抢占，但仍不为每条线程分配独立内核栈，不保存或恢复可挂起的 S 态调用上下文；这两项不在本书实现范围内。

### 7.2　给每个进程建立并回收独立页表

沿用第六章的虚拟地址。UART `0x10000000` 和用户代码 `0x20000000` 同属根页表第 0 项，却位于不同的次级表项。创建进程时复制根表，也复制根表第 0 项指向的第 1 级页表。UART 的第 0 级表仍共享，用户代码和栈使用自己的第 0 级表。内核在不同根表下都能访问当前的内核栈与设备。

在 `source/mm/vm.h` 中把旧的 `vm_map_user_page` 声明替换为下列布局常量与接口。保留 `vm_init`。

```c
#define USER_TEXT_VA  0x20000000ul
#define USER_STACK_VA 0x20002000ul

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);
```

在 `source/mm/vm.c` 的 `active_root` 声明旁加入 `static unsigned long *kernel_root;`。在 `vm_init` 设置 `active_root = root;` 后加入 `kernel_root = root;`。用下面的实现替换旧的 `vm_map_user_page` 函数。

```c
static void copy_table(unsigned long *dest, const unsigned long *source)
{
    for (unsigned int i = 0; i < 512; ++i) {
        dest[i] = source[i];
    }
}

unsigned long *vm_space_create(void)
{
    KASSERT(kernel_root != 0);
    KASSERT((kernel_root[0] & PTE_V) != 0);

    unsigned long *root = new_table();
    unsigned long *low = new_table();
    copy_table(root, kernel_root);
    copy_table(low, (const unsigned long *)pa_from_pte(kernel_root[0]));
    root[0] = pte_from_pa((unsigned long)low) | PTE_V;
    return root;
}

void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);
    KASSERT(va == USER_TEXT_VA || va == USER_STACK_VA);
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(root, va, (unsigned long)pa, perm);
}

void vm_activate(unsigned long *root)
{
    if (root == 0) {
        root = kernel_root;
    }
    KASSERT(root != 0);

    unsigned long satp = SATP_SV39 | ((unsigned long)root >> 12);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(satp) : "memory");
    active_root = root;
}

void vm_space_destroy(unsigned long *root)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned int slot = (USER_TEXT_VA >> 21) & 0x1ffu;
    KASSERT((low[slot] & PTE_V) != 0);
    unsigned long *leaves = (unsigned long *)pa_from_pte(low[slot]);
    unsigned int released = 0;

    for (unsigned int i = 0; i < 512; ++i) {
        if ((leaves[i] & PTE_V) != 0) {
            KASSERT((leaves[i] & PTE_U) != 0);
            page_free((void *)pa_from_pte(leaves[i]));
            ++released;
        }
    }

    KASSERT(released == 2);
    page_free(leaves);
    page_free(low);
    page_free(root);
}
```

两个地址空间都使用 ASID 0，切换 `satp` 后执行本 hart 的 `sfence.vma`，清掉旧地址空间的转换缓存。退出先切换到内核根表，再回收进程私有的两张用户页和三级页表中属于该进程的三个页表页。共享的 UART 与内核页表节点继续保留。 [RISC-V S 态地址转换规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

### 7.3　把陷阱帧扩展为完整的用户整数上下文

第六章只需在原用户程序内返回，C 调用约定会保存 `s0–s11`。本章可能改为恢复另一个进程，因此也要把这些寄存器和 `gp`、`tp` 写入进程的陷阱帧。

在 `source/kernel/trap.h` 的结构体 `from_user` 后加入：

```c
    unsigned long s[12];
    unsigned long gp;
    unsigned long tp;
```

把原来的大小断言替换为：

```c
_Static_assert(offsetof(struct trap_frame, s) == 144, "s0 offset");
_Static_assert(offsetof(struct trap_frame, gp) == 240, "gp offset");
_Static_assert(offsetof(struct trap_frame, tp) == 248, "tp offset");
_Static_assert(sizeof(struct trap_frame) == 256, "trap frame size");
```

在 `source/kernel/trap_entry.S` 中，将两处陷阱入口的 `addi sp, sp, -144` 改为 `-256`，两处返回的 `addi sp, sp, 144` 改为 `256`。原来的成员偏移保持原值。在保存 `a7` 后、给 C 分发函数设置 `a0` 前插入：

```asm
    sd      s0,  144(sp)
    sd      s1,  152(sp)
    sd      s2,  160(sp)
    sd      s3,  168(sp)
    sd      s4,  176(sp)
    sd      s5,  184(sp)
    sd      s6,  192(sp)
    sd      s7,  200(sp)
    sd      s8,  208(sp)
    sd      s9,  216(sp)
    sd      s10, 224(sp)
    sd      s11, 232(sp)
    sd      gp,  240(sp)
    sd      tp,  248(sp)
```

紧接着在恢复 `a7` 后、读取 `136(sp)` 判断返回方向之前插入：

```asm
    ld      s0,  144(sp)
    ld      s1,  152(sp)
    ld      s2,  160(sp)
    ld      s3,  168(sp)
    ld      s4,  176(sp)
    ld      s5,  184(sp)
    ld      s6,  192(sp)
    ld      s7,  200(sp)
    ld      s8,  208(sp)
    ld      s9,  216(sp)
    ld      s10, 224(sp)
    ld      s11, 232(sp)
    ld      gp,  240(sp)
    ld      tp,  248(sp)
```

给 `user_enter` 增加第三个参数作为进程编号。在它的 `mv sp, a1` 之后加入 `mv a0, a2`，并从后面的 `.irp` 清零列表中移除 `a0`，继续清零其他列出的寄存器。

### 7.4　实现两个进程的主动切换

在 `source/abi/syscall.h` 里加入 `#define ABI_SYS_YIELD 3`。调用参数为空，进程恢复后返回 0。第六章已有的编号、语义及 `-ENOSYS` 返回值保持兼容。

在 `source/kernel/user.h` 中用下面的声明替换旧的 `user_syscall` 声明。入参 `next_pc` 是原进程 `ecall` 的下一条指令，返回值是实际应恢复的进程的 PC。

```c
unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc);
```

在 `source/kernel/trap.c` 中，把 `CAUSE_U_ECALL` 分支完整替换为：

```c
    if (cause == CAUSE_U_ECALL && frame->from_user != 0) {
        unsigned long resume_pc = user_syscall(frame, pc + 4);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }
```

用下面的完整内容替换 `source/kernel/user.c`。调度只发生在 `yield` 或 `exit`，第三章至第五章的启动自检入口照旧。

```c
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
```

第一次进入进程 A 用 `user_enter`。第一次切到 B 时，陷阱返回会使用 B 创建时准备好的寄存器和入口。两个进程都运行过之后，同一条返回路径恢复各自保存的 PC 和栈。退出回收完成后，分配器应立即复用最后归还的根页表页，这里用一次分配和归还验证它已经回到空闲链表。

### 7.5　用同一个用户程序验证上下文隔离

把 `source/user/hello.S` 替换为下面的代码。每个进程在相同的栈虚拟地址存入自己的字母，恢复后读取并核对；轮次保存在 `s1`。如果栈错误共享，或切换没有恢复 `s0`、`s1`，串口顺序或退出状态就会异常。

```asm
#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s1, '1'
    addi    sp, sp, -16
    sd      s0, 0(sp)

.Lround:
    mv      a0, s0
    jal     ra, .Lputchar
    mv      a0, s1
    jal     ra, .Lputchar
    li      a0, 10
    jal     ra, .Lputchar

    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed

    addi    s1, s1, 1
    li      t0, '3'
    blt     s1, t0, .Lround

    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lputchar:
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

<a id="verify-ch07"></a>

### 7.6　记录串口与 GDB 验收

**动手练习：** 记录两对值并解释为什么虚拟栈地址相同并不破坏隔离。预期 `satp` 不同、保存的用户栈地址相同。某进程反复打印第一行时检查保存的让出 PC 是否前进；若 B 打印了 A 的标签，检查两份现场和初始参数。

沿用第六章的构建入口。看到最后一行后按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch07 qemu 2>&1 | tee evidence/ch07/serial.log
```

```text
[proc] two address spaces ready
A1
B1
A2
B2
[proc] exit A status=0x00
[proc] exit B status=0x00
[proc] both address spaces reclaimed
```

另开两个终端，分别运行 `make -C source BUILD=../build/ch07 qemu-gdb` 和 `gdb-multiarch -q build/ch07/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch07/gdb-switch.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p/x ((struct trap_frame *)$a0)->s[0]
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p/x ((struct trap_frame *)$a0)->s[0]
detach
set logging enabled off
quit
```

两次停点都对应 `yield`，用户栈指针应都是 `0x20002ff0`，两个 `satp` 的根页表物理页号应不同，保存的 `s0` 应依次为 `0x41`（A）和 `0x42`（B）。脱离 GDB 后，等 QEMU 打印剩余的退出与回收消息，再退出。

| 检查项   | 通过标准                                             | 优先排查                                                            |
| -------- | ---------------------------------------------------- | ------------------------------------------------------------------- |
| 地址空间 | GDB 的两次 `satp` 不同，但用户栈地址相同           | 根表及第 1 级表是否确实复制，`vm_activate` 是否写入并刷新地址转换 |
| 上下文   | 串口依次打印 `A1 B1 A2 B2`，两个进程退出状态均为零 | `sepc`、`a0`、用户栈指针以及 `s0–s11` 的保存和恢复           |
| 回收     | 最后输出 `[proc] both address spaces reclaimed`    | 是否先切离旧根表，是否只释放进程私有页                              |

本章示例在 QEMU 10.2.1 上实测输出了 `A1 → B1 → A2 → B2`，两进程均以 `0x00` 退出。GDB 在两次让出时读到了不同的 `satp`，两个用户栈指针同为 `0x20002ff0`，保存的 `s0` 分别为 `0x41` 与 `0x42`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

