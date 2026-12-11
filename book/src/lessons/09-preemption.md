<a id="lab-ch09"></a>

## 第 9 章　抢占调度、三核启动与 SMP 基础设施

> **动手入口：** [本章源码](../../../course/lessons/09-preemption) · [手动验收](#verify-ch09) · 自动验收 `python3 -m tools.course verify 09`。先想一想：多任务一定需要多核吗？

第八章的线程要主动调用 `yield` 才会换人。本章用时钟中断让两个用户线程即使一直轮询也能交替执行。同时让 QEMU 的三个 hart 都进入 S 态，各自使用启动栈并完成上线登记。用户调度仍由 hart 0 独占，hart 1 和 hart 2 完成初始化后等待。这样可以分别验证抢占和多 hart 启动，第 10 章再引入共享资源的并行访问。

### 9.1　确定启动约定

```bash
mkdir -p evidence/ch09
```

| 对象     | hart 0                                     | hart 1、2                                      |
| -------- | ------------------------------------------ | ---------------------------------------------- |
| 复位入口 | 设置独立启动栈，清零全局 BSS               | 设置各自的启动栈                               |
| S 态入口 | `s_main`，初始化全局内核和页表           | `smp_secondary`，等候页表发布                |
| 上线之后 | 等待全部 hart 就绪，运行用户线程和时钟调度 | 切入内核页表，安装本 hart 的陷阱入口，然后等待 |

### 9.2　为三个 hart 建立独立启动栈

在 `source/linker.ld` 中用下面的段替换旧的 `.stack`。保留紧随其后的、按页对齐的 `__kernel_end`，物理页分配器会据此避开全部启动栈。

```ld
    .stack ALIGN(16) (NOLOAD) : {
        __boot_stack_base = .;
        . += 3 * 4096;
        __stack_top = .;
    } :data
```

替换 `source/boot/entry.S`：

```asm
    .equ HART_LIMIT, 3
    .equ STACK_SHIFT, 12

    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    a0, mhartid
    li      t0, HART_LIMIT
    bgeu    a0, t0, m_park

    lla     sp, __boot_stack_base
    addi    t0, a0, 1
    slli    t0, t0, STACK_SHIFT
    add     sp, sp, t0

    bnez    a0, .Lstart_m
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lstart_m
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lstart_m:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park

    .section .data.boot, "aw", @progbits
    .balign 4
    .globl boot_ready
boot_ready:
    .word   0
```

各 hart 的栈顶是 `__boot_stack_base + (hartid + 1) × 4096`。把发布标记 `boot_ready` 放在 ELF 的可装载数据段里，QEMU 复位前就已将其装载为零。这样从 hart 可以等待这个标记，而 hart 0 此时仍在清零 BSS。

在 `source/boot/mstart.S` 中，将最后从 `lla t0, s_main` 到 `mret` 的片段替换为：

```asm
    beqz    a0, .Lprimary
    lla     t0, smp_secondary
    j       .Lenter_s
.Lprimary:
    lla     t0, s_main
.Lenter_s:
    csrw    mepc, t0
    mret
```

所有 hart 都执行已有的 PMP、委托和 Sstc 设置。入口代码把 `mhartid` 放在 `a0`，`m_start` 保留这个参数，因此从 hart 的 C 入口能取得自己的编号。QEMU 在 `virt` 上通过 `-smp` 指定虚拟 CPU 数量。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html)

### 9.3　发布内核页表并确认上线

**新增 `source/kernel/smp.h`**

```c
#ifndef CORTEX_KERNEL_SMP_H
#define CORTEX_KERNEL_SMP_H

void smp_start(void);
_Noreturn void smp_secondary(unsigned long hart);

#endif
```

**新增 `source/kernel/smp.c`**

```c
#include "smp.h"
#include "panic.h"
#include "trap.h"
#include "../drivers/uart.h"

enum { HART_LIMIT = 3 };

_Static_assert(CORTEX_BOOT_HARTS >= 1 && CORTEX_BOOT_HARTS <= HART_LIMIT,
               "chapter supports one to three harts");

extern unsigned int boot_ready;
static unsigned long boot_satp;
static unsigned int online[HART_LIMIT];

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

void smp_start(void)
{
    __asm__ volatile ("csrr %0, satp" : "=r"(boot_satp));
    KASSERT((boot_satp >> 60) == 8);
    __atomic_store_n(&online[0], 1, __ATOMIC_RELEASE);
    __atomic_store_n(&boot_ready, 1, __ATOMIC_RELEASE);

    unsigned long started = read_time();
    for (unsigned int hart = 0; hart < CORTEX_BOOT_HARTS; ++hart) {
        while (__atomic_load_n(&online[hart], __ATOMIC_ACQUIRE) == 0) {
            KASSERT(read_time() - started < 100000000ul);
        }
        uart_puts("[smp] hart ");
        uart_putc((char)('0' + hart));
        uart_puts(" online in S-mode\n");
    }
}

_Noreturn void smp_secondary(unsigned long hart)
{
    while (__atomic_load_n(&boot_ready, __ATOMIC_ACQUIRE) == 0) {
    }

    KASSERT(hart > 0 && hart < HART_LIMIT);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(boot_satp) : "memory");
    trap_init();
    __atomic_store_n(&online[hart], 1, __ATOMIC_RELEASE);

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

主 hart 写好 `boot_satp` 后，以 release store 发布 `boot_ready`。从 hart 用 acquire load 看到发布后，才能使用页表。它写自己的 `satp`、刷新自己的地址转换并安装 `stvec`，最后发布上线状态。上线消息统一由 hart 0 输出，避免多个 hart 同时写串口。这里的原子标记负责一次性启动同步。

在 `source/kernel/main.c` 加入 `#include "smp.h"`，在最后的 `user_run();` **之前**调用 `smp_start();`，即先完成原有的 Sv39 验收，再发布内核页表。

在 `source/Makefile` 把 `CPUS ?= 1` 改为 `CPUS ?= 3`，给 `OBJECTS` 追加 `$(BUILD)/smp.o`，给 `main.o` 的依赖加上 `kernel/smp.h`，再加入：

```makefile
$(BUILD)/smp.o: kernel/smp.c kernel/smp.h kernel/panic.h kernel/trap.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_BOOT_HARTS=$(CPUS) -c $< -o $@
```

同一个 `CPUS` 既指定 QEMU 的 hart 数，也指定主 hart 要等待的上线数量。改变该参数时换一个 `BUILD` 目录，因为 Make 根据文件时间判断是否重编。

### 9.4　让时钟中断触发用户线程切换

在 `source/kernel/trap.h` 添加：

```c
void timer_user_start(void);
void timer_user_stop(void);
```

在 `source/kernel/user.h` 添加 `unsigned long user_preempt(struct trap_frame *frame, unsigned long pc);`。第八章的 `yield` 仍可用，下面让时钟中断复用同一个调度入口。

在 `source/kernel/trap.c` 的常量枚举添加 `PREEMPT_INTERVAL = 50000,`，紧接 `timer_deadline` 声明添加 `static int user_timer;`。在 `arm_timer` 中把设置比较值的赋值改成：

```c
    timer_deadline = now + (user_timer ? PREEMPT_INTERVAL : TIMER_INTERVAL);
```

在 `timer_demo_ticks` 后添加：

```c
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
```

在时钟中断分支中，紧接 `unsigned long now = read_time();` 插入下方代码，保留原来的三次启动节拍处理。周期约为 5 毫秒，用来演示调度。U 态执行时，可以接收已经单独使能的 S 态时钟中断，即使 S 态的全局中断使能位是关闭的。 [RISC-V S 态中断规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html) · [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

```c
        if (user_timer) {
            if (now >= timer_deadline) {
                arm_timer(now);

                if (frame->from_user != 0) {
                    unsigned long resume_pc = user_preempt(frame, pc);
                    __asm__ volatile ("csrw sepc, %0"
                                      :: "r"(resume_pc) : "memory");
                }
            }
            return;
        }
```

在 `source/kernel/user.c` 复用第八章的 `copy_frame` 和 `resume`。在 `resume` 和 `finish` 之间添加：

```c
unsigned long user_preempt(struct trap_frame *frame, unsigned long pc)
{
    copy_frame(&current->frame, frame);
    current->pc = pc;
    current->state = READY;
    return resume(frame, pick_next());
}
```

把 `ABI_SYS_YIELD` 分支中写入 `frame->a[0] = 0;` 之后的保存和切换代码替换为 `return user_preempt(frame, next_pc);`。在 `user_run` 调用 `user_enter` 前加入 `timer_user_start();`。在 `finish` 确认 `shared_space.refs == 0` 且根表已释放之后、打印回收消息以前加入 `timer_user_stop();`。

**两个返回地址的区别**。系统调用把 `ecall` 之后的地址交给调度器，定时器中断把原始 `sepc` 交给调度器。中断路径也保留原来的 `a0`。否则，时钟一到就可能跳过尚未执行的用户指令，或破坏用户程序正在使用的寄存器。

### 9.5　构造没有主动让出的用户程序

用下面的代码替换 `source/user/hello.S`。两个线程交替读写共享页上的阶段值。A 发布阶段 1 后要等 B 发布 2，B 发布 2 后又要等 A 发布 3。等待循环里没有 `ecall`，因此靠时钟抢占才能继续。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      t1, 1
.Lb_wait_1:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_1
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 2
    sd      t0, 0(s2)

    li      t1, 3
.Lb_wait_3:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_3
    li      s1, '2'
    jal     ra, .Lprint
    j       .Lsuccess

.Lthread_a:
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 1
    sd      t0, 0(s2)

    li      t1, 2
.La_wait_2:
    ld      t0, 0(s2)
    bne     t0, t1, .La_wait_2
    li      s1, '2'
    jal     ra, .Lprint
    li      t0, 3
    sd      t0, 0(s2)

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

.Lprint:
    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s1
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

这个共享阶段值由同一个 hart 上的两个用户线程交替访问。hart 1、2 没有运行该用户程序。

<a id="verify-ch09"></a>

### 9.6　验证三核上线和时钟抢占

**动手练习：** 用单 hart 作为对照，解释这为何能支持分时，却不能证明性能加速或跨 hart 用户调度。

分别运行三 hart 版和单 hart 对照版。看到地址空间回收消息后，按 **Ctrl+A**、**X** 退出对应的 QEMU，再运行下一条。

```bash
make -C source BUILD=../build/ch09 CPUS=3 qemu \
  2>&1 | tee evidence/ch09/serial-smp.log
make -C source BUILD=../build/ch09-single CPUS=1 qemu \
  2>&1 | tee evidence/ch09/serial-single.log
```

三 hart 版应显示 hart 0、1、2 上线。单 hart 版只显示 hart 0 上线。两种镜像都应按 `A1 → B1 → A2 → B2` 输出用户标记，随后两线程以 `0x00` 退出并释放共享地址空间。退出消息与最后一个用户标记的相对位置可能随时钟时序变化。

两个终端分别运行 `make -C source BUILD=../build/ch09 CPUS=3 qemu-gdb` 和 `gdb-multiarch -q build/ch09/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch09/gdb-preempt.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
info threads
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
p/x ((struct trap_frame *)$a0)->user_sp
continue
p/x $scause
p/x $sepc
p/x $a1
p/x ((struct trap_frame *)$a0)->user_sp
detach
set logging enabled off
quit
```

| 检查项         | 通过标准                                                                                  | 优先排查                                                 |
| -------------- | ----------------------------------------------------------------------------------------- | -------------------------------------------------------- |
| 三个 hart 上线 | GDB 可枚举三个 CPU，串口显示三个 hart 均进入 S 态                                         | 启动栈布局、`mepc` 的入口选择、`boot_ready` 发布顺序 |
| 时钟驱动切换   | 两次停点的 `scause` 都为 `0x8000000000000005`，传入的 `a1` 分别与当次 `sepc` 相同 | `sie.STIE`、`stimecmp`、是否误把时钟的返回地址加了 4 |
| 用户上下文     | 两次停点的用户 SP 分别属于 A 与 B，串口有完整的四个标记                                   | 陷阱帧保存、`pick_next` 选择、暂停调试后是否继续运行   |
| 单 hart 对照   | 只有 hart 0 上线，用户线程仍可交替完成                                                    | `CPUS` 对应的独立构建目录与编译参数                    |

本章示例在 QEMU 10.2.1 上通过了三 hart 和单 hart 两次启动。三 hart 镜像的 GDB 会话枚举了 CPU 0、1、2，两次用户抢占都由 `scause=0x8000000000000005` 触发，交给调度器的恢复地址分别与当次 `sepc` 一致。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

