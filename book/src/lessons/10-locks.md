<a id="lab-ch10"></a>

## 第 10 章　原子操作、自旋锁、阻塞互斥与唤醒

> **动手入口：** [本章源码](../../../course/lessons/10-locks) · [手动验收](#verify-ch10) · 自动验收 `python3 -m tools.course verify 10`。先想一想：自旋和阻塞都在等，谁能继续工作？

第九章启动了三个 hart，但只有 hart 0 在调度用户线程。本章先让三个 hart 并发更新两组内核计数器，再让 hart 0 上的两个用户线程争用同一把阻塞互斥锁。这样可以分别验证多核短临界区的自旋保护，以及等待较久时的线程阻塞和唤醒。

### 10.1　约定验收

```bash
mkdir -p evidence/ch10
```

| 实验     | 验证什么                                                                      |
| -------- | ----------------------------------------------------------------------------- |
| 原子加法 | 三个 hart 各加 2,000 次，最终总数为 6,000                                     |
| 自旋锁   | 三个 hart 保护同一个普通计数器，最终总数也为 6,000                            |
| 阻塞互斥 | A 持锁时 B 进入 `BLOCKED`。A 解锁后把锁交给 B，B 被调度回来后读取临界区数据 |

### 10.2　实现原子计数与自旋锁

**新增 `source/kernel/sync.h`**

```c
#ifndef CORTEX_KERNEL_SYNC_H
#define CORTEX_KERNEL_SYNC_H

void sync_hart_run(unsigned int hart, unsigned int participants);
void sync_verify(unsigned int participants);

#endif
```

**新增 `source/kernel/sync.c`**

```c
#include "sync.h"
#include "panic.h"
#include "../drivers/uart.h"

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
```

独立计数器只需要不可分割的加法，因此用 relaxed。自旋锁用 acquire 取得锁、release 归还锁，让下一个持锁者看见前一个持锁者修改的普通数据。内层先读锁状态，避免锁被占用时反复尝试原子交换。这里的临界区只有一次加法，持锁过程不会等待 I/O 或主动调度。 [GCC 原子操作内建函数](https://gcc.gnu.org/onlinedocs/gcc/_005f_005fatomic-Builtins.html) · [RISC-V 原子指令扩展](https://docs.riscv.org/reference/isa/unpriv/a-st-ext.html)

在 `source/kernel/smp.c` 加入 `#include "sync.h"`，在 `smp_start` 完成全部上线检查和打印之后加入：

```c
    sync_hart_run(0, CORTEX_BOOT_HARTS);
    sync_verify(CORTEX_BOOT_HARTS);
```

在 `smp_secondary` 发布 `online[hart]` 后、进入 `wfi` 循环前加入：

```c
    sync_hart_run((unsigned int)hart, CORTEX_BOOT_HARTS);
```

从 hart 完成计数后仍返回等待。用户线程和互斥锁状态继续由 hart 0 处理。构建时给 `source/Makefile` 的 `OBJECTS` 追加 `$(BUILD)/sync.o`，给 `smp.o` 的依赖列表加 `kernel/sync.h`，并加入以下规则：

```makefile
$(BUILD)/sync.o: kernel/sync.c kernel/sync.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

### 10.3　增加阻塞互斥调用和观察字段

在 `source/abi/syscall.h` 的守卫内加入：

```c
#define ABI_SYS_MUTEX_LOCK 4
#define ABI_SYS_MUTEX_UNLOCK 5
#define ABI_EPERM 1
#define ABI_EDEADLK 35
```

| 调用             | 结果                                                                                           |
| ---------------- | ---------------------------------------------------------------------------------------------- |
| `mutex_lock`   | 锁空闲时立即取得并返回 0。已有其他持有者时挂起，取得锁后返回 0。当前持有者重复加锁返回 `-35` |
| `mutex_unlock` | 当前持有者释放锁或把锁交给等待线程，返回 0。其他线程解锁返回 `-1`                            |

本章只有一把演示锁和两个线程，因此一个等待槽就足够。等待线程保持对地址空间的引用，只退出就绪集合。解锁依次转移所有权、清空等待槽、把等待者设回 `READY`。它实际何时运行由调度器决定。

在 `source/abi/user_layout.h` 的守卫内加入：

```c
#define USER_MUTEX_ARMED_OFFSET   0
#define USER_MUTEX_WAITING_OFFSET 8
#define USER_MUTEX_VALUE_OFFSET   16
```

三个字段都在第八章的共享数据页里。A 持锁后写第一个字段。第二个字段是演示专用的观察点，内核只在 B 真正进入 `BLOCKED` 后写入。最后一个字段存放受锁保护的数据。这样可以稳定复现阻塞，再由 A 解锁，避免测试依赖两个线程恰巧在某一条指令间被抢占。

### 10.4　在线程调度器中实现等待和交接

在 `source/kernel/user.c` 中把线程状态枚举改成 `{ READY, RUNNING, BLOCKED, EXITED }`。在 `current` 声明之后添加：

```c
static struct thread *mutex_owner;
static struct thread *mutex_waiter;
static volatile unsigned long *mutex_demo_waiting;
```

在 `space_init` 末尾，为演示字段保留物理页的恒等映射地址。内核通过它报告 B 已阻塞，用户线程通过原先的用户映射读取同一字段。

```c
    mutex_demo_waiting = (volatile unsigned long *)
                         ((unsigned char *)data + USER_MUTEX_WAITING_OFFSET);
```

在 `user_preempt` 和 `finish` 之间加入以下三个函数。它们在 hart 0 的系统调用处理路径执行，此时 S 态全局中断关闭。因此更新等待者、线程状态和返回值的过程可串行完成。

```c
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
```

在 `finish` 中，紧接 `KASSERT(space != 0);` 插入下面的清理。持锁者退出也会释放锁，本章没有对未完成的临界区数据做恢复。

```c
    KASSERT(mutex_waiter != current);
    if (mutex_owner == current) {
        mutex_release();
    }
```

在 `finish` 确认共享地址空间引用数为零的断言之后添加 `KASSERT(mutex_owner == 0 && mutex_waiter == 0);` 与 `mutex_demo_waiting = 0;`，随后沿用原有的定时器关闭与等待逻辑。

在 `user_syscall` 的 `switch` 中、`default` 之前加入：

```c
    case ABI_SYS_MUTEX_LOCK:
        return mutex_lock(frame, next_pc);

    case ABI_SYS_MUTEX_UNLOCK:
        return mutex_unlock(frame, next_pc);
```

被阻塞线程的保存现场已经把 `a0` 设为 0，返回 PC 指向 `ecall` 之后。它只有在锁转交给自己并再次被选中时，才会从那里继续。第八章的 `pick_next` 只选 `READY`，因此阻塞等待期间该线程不会继续执行。

### 10.5　构造持锁、阻塞和唤醒的用户程序

替换 `source/user/hello.S`。A 先持锁并验证重复加锁错误。B 先验证非持有者解锁错误，再真正请求锁。A 只在内核报告 B 已阻塞之后写数据并解锁。B 醒来后核对数据，并用一次成功解锁确认自己确实拿到了所有权。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

.Lwait_armed:
    ld      t0, USER_MUTEX_ARMED_OFFSET(s2)
    beqz    t0, .Lwait_armed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    li      t0, -ABI_EPERM
    bne     a0, t0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed
    ld      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      t1, 42
    bne     t0, t1, .Lfailed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed

    lla     s0, .Lobserved
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

.Lthread_a:
    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    li      t0, -ABI_EDEADLK
    bne     a0, t0, .Lfailed

    li      t0, 1
    sd      t0, USER_MUTEX_ARMED_OFFSET(s2)
.Lwait_blocked:
    ld      t0, USER_MUTEX_WAITING_OFFSET(s2)
    beqz    t0, .Lwait_blocked

    li      t0, 42
    sd      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed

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
    .size _user_start, . - _user_start

    .section .rodata.user, "a", @progbits
.Lobserved:
    .asciz  "[user] B woke with ownership and read 42\n"
```

这里 A 轮询的是**测试观察字段**，用于确保实验确实覆盖阻塞。真正争用互斥锁的 B 在系统调用中脱离运行队列，既没有在用户态轮询锁，也没有在内核中自旋等待锁。

<a id="verify-ch10"></a>

### 10.6　记录三核计数和阻塞现场

**动手练习：** 如果只唤醒 B、owner 却仍为空，lock 返回的契约还成立吗？B 没进展时查状态和保存的 PC；计数不一致时查原子更新、锁内存序和 done 汇合。

在项目根目录运行：

```bash
make -C source BUILD=../build/ch10 CPUS=3 qemu \
  2>&1 | tee evidence/ch10/serial.log
```

串口应依次出现以下关键消息。两条线程退出消息可能穿插其中，但退出状态都应为 `0x00`。看到地址空间回收后按 **Ctrl+A**、**X** 退出。

```text
[sync] atomic and spinlock counters match
[mutex] acquired A
[mutex] blocked B
[mutex] handoff A -> B
[user] B woke with ownership and read 42
```

两个终端分别运行 `make -C source BUILD=../build/ch10 CPUS=3 qemu-gdb` 和 `gdb-multiarch -q build/ch10/kernel.elf`。在 GDB 录制计数和两次有效解锁。条件断点跳过 B 在初始阶段故意发起的无权解锁。

```gdb
set logging file evidence/ch10/gdb-sync.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *user_run
continue
p atomic_counter
p protected_counter
disable 1
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 5 && mutex_owner == current
continue
p mutex_owner->id
p mutex_waiter->id
p mutex_waiter->state
continue
p mutex_owner->id
p mutex_waiter == 0
detach
set logging enabled off
quit
```

| 停点             | 预期结果                                           |
| ---------------- | -------------------------------------------------- |
| `user_run`     | 原子计数和自旋锁计数均为 6,000                     |
| A 第一次有效解锁 | 持有者为 0，等待者为 1，等待者的状态是 `BLOCKED` |
| B 随后的有效解锁 | 持有者为 1，等待槽为空，说明 B 已接手锁            |

脱离 GDB 后，等待 QEMU 的终端打印线程退出和回收结果，再退出 QEMU。

本章示例在 QEMU 10.2.1 上实测。GDB 两组计数均得到 6,000。A 解锁前观察到 B 为 `BLOCKED`，B 随后成为持有者且等待槽为空。串口确认 B 读取了 42，两线程均以 `0x00` 退出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

