# 第二篇　接管硬件并进入用户态

<a id="lab-ch04"></a>

## 第 4 章　S 态陷阱、时钟与第一次中断

> **动手入口：** [本章源码](../../../course/lessons/04-traps) · [手动验收](#verify-ch04) · 自动验收 `python3 -m tools.course verify 04`。先想一想：每次陷阱都要跨过一条指令吗？

第三章用串口和 GDB 观察了内核启动。本章让内核在运行中接住两类事件：先主动执行一次 `ecall`，验证 S 态陷阱入口和 `sret` 返回，再让时钟硬件异步触发三次定时器中断。第三次中断后关闭定时器中断，主流程打印验收结果。

### 4.1　准备陷阱实验

在 Ubuntu 项目根目录执行。演示仍使用 QEMU `virt`、单 hart、Bare 地址转换和 `-bios none`。本章为虚拟 CPU 显式启用 **Sstc**，让 S 态使用 `stimecmp` 管理自己的时钟。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

```bash
mkdir -p evidence/ch04
```

| 事件                      | `scause`             | 返回点                                    |
| ------------------------- | ---------------------- | ----------------------------------------- |
| 在 S 态主动执行 `ecall` | `0x0000000000000009` | `sepc + 4`，跳过这条固定为 4 字节的指令 |
| S 态时钟中断              | `0x8000000000000005` | 保留 `sepc`，继续被打断的执行           |

RV64 的 `scause` 最高位区分中断与同步异常。硬件进入 S 态陷阱时写入 `sepc`、`scause` 等 CSR，清除 `sstatus.SIE` 并跳到 `stvec`，通用寄存器由入口代码保存。 [RISC-V S 态架构规范](https://docs.riscv.org/reference/isa/priv/supervisor.html)

### 4.2　在 M 态配置委托和时钟权限

在 `source/boot/mstart.S` 中保留第二章的 `csrw satp, zero`。紧接它的两条清零委托指令替换为下面这段，后续 PMP 和 `mret` 流程照旧。

```asm
    li      t0, (1 << 9)
    csrw    medeleg, t0

    li      t0, (1 << 5)
    csrw    mideleg, t0

    li      t0, (1 << 1)
    csrs    mcounteren, t0

    li      t0, 0x8000000000000000
    csrs    menvcfg, t0
```

`medeleg[9]` 将 S 态的 `ecall` 委托给 S 态，`mideleg[5]` 委托 S 态时钟中断。`mcounteren.TM` 和 `menvcfg.STCE` 允许 S 态访问时间计数器及比较寄存器。本章的 `ecall` 只用于内部自检，用户态系统调用在后续章节接入。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

### 4.3　保存寄存器并建立陷阱入口

**新增 `source/kernel/trap_entry.S`**

```asm
    .section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    addi    sp, sp, -128
    sd      ra,   0(sp)
    sd      t0,   8(sp)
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

    call    s_trap_dispatch

    ld      ra,   0(sp)
    ld      t0,   8(sp)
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
    addi    sp, sp, 128
    sret
    .size s_trap_entry, . - s_trap_entry
```

中断可能发生在任意指令附近，所以在调用 C 函数前保护 `ra`、`t0–t6` 和 `a0–a7`。其余按本章整数调用约定由被调用函数保持，或者由 ABI 保留其用途。本章陷阱使用当前内核栈，入口保持栈的 16 字节对齐，处理期间保持全局中断关闭。这套入口的适用范围是当前单 hart 的 S 态内核执行流。用户态进入内核时，再引入完整的陷阱帧与内核栈切换。

### 4.4　分发异常和定时器中断

**新增 `source/kernel/trap.h`**

```c
#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

void trap_init(void);
void trap_self_test(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);

#endif
```

**新增 `source/kernel/trap.c`**

```c
#include "trap.h"
#include "panic.h"
#include "../drivers/uart.h"

enum {
    CAUSE_S_ECALL = 9,
    CAUSE_S_TIMER = 5,
    SSTATUS_SIE = 1u << 1,
    SIE_STIE = 1u << 5,
    TIMER_INTERVAL = 1000000,
    TIMER_LIMIT = 3,
};

#define SCAUSE_INTERRUPT (1ul << 63)

extern void s_trap_entry(void);

static volatile unsigned int ecall_count;
static volatile unsigned int ticks;
static unsigned long timer_deadline;

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

static void arm_timer(unsigned long now)
{
    timer_deadline = now + TIMER_INTERVAL;
    __asm__ volatile ("csrw 0x14d, %0" :: "r"(timer_deadline) : "memory");
}

void trap_init(void)
{
    __asm__ volatile ("csrw stvec, %0" :: "r"(s_trap_entry) : "memory");
}

void trap_self_test(void)
{
    unsigned int before = ecall_count;
    __asm__ volatile ("ecall" ::: "memory");
    KASSERT(ecall_count == before + 1);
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

void s_trap_dispatch(void)
{
    unsigned long cause;
    unsigned long pc;
    unsigned long value;
    __asm__ volatile ("csrr %0, scause" : "=r"(cause));
    __asm__ volatile ("csrr %0, sepc" : "=r"(pc));

    if (cause == CAUSE_S_ECALL) {
        ++ecall_count;
        __asm__ volatile ("csrw sepc, %0" :: "r"(pc + 4) : "memory");
        return;
    }

    if (cause == (SCAUSE_INTERRUPT | CAUSE_S_TIMER)) {
        unsigned long now = read_time();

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

    __asm__ volatile ("csrr %0, stval" : "=r"(value));
    print_csr("[trap] scause=", cause);
    print_csr("[trap] sepc=", pc);
    print_csr("[trap] stval=", value);
    panic_at(__FILE__, __LINE__, "unexpected S-mode trap");
}
```

`0x14d` 是 `stimecmp` 的 CSR 编号。当 `time >= stimecmp` 时，定时器产生待处理中断。代码先设比较值，再打开 `sie.STIE` 和 `sstatus.SIE`。每次到期用当前时间加间隔重新设定比较值，第三次则关闭 `sie.STIE`。比较值更新后，待决位的变化可能有延迟，所以处理程序用 `now >= timer_deadline` 再确认一次，避免提前收到的中断重复增加计数。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

`TIMER_INTERVAL` 的单位是时间计数器刻度。QEMU `virt` 默认以 10 MHz 时间基准工作，在本章配置下每隔约 100 毫秒到期一次。 [QEMU RISC-V ACLINT 定义](https://github.com/qemu/qemu/blob/v10.2.0/include/hw/intc/riscv_aclint.h)

### 4.5　接入启动流程和构建

在 `source/kernel/main.c` 的头文件列表加入 `#include "trap.h"`。把下面代码插入第三章的 `[boot] assertions passed; entering idle` 输出**之前**。保留原来的串口初始化、故障镜像开关和最后的等待循环。

```c
    trap_init();
    trap_self_test();
    uart_puts("[trap] S-mode ecall returned\n");

    timer_demo_start();
    while (timer_demo_ticks() < 3) {
    }
    KASSERT(timer_demo_ticks() == 3);
    uart_puts("[timer] received 3 supervisor interrupts\n");
```

这里用短轮询等到第三次中断，便于先验证时钟交付。定时器事件由 QEMU 触发，主循环只观察中断处理程序更新的计数。将 `[boot] assertions passed; entering idle` 留在最后，就能从日志看出控制流回到了主流程。

在 `source/Makefile` 顶部的可覆盖变量后加入：

```makefile
QEMU_CPU ?= rv64,sstc=true
```

在 `OBJECTS` 末尾加上 `$(BUILD)/trap_entry.o $(BUILD)/trap.o`。在 `main.o` 的依赖列表中加上 `kernel/trap.h`，保留第三章的其他依赖与 `PANIC_TEST` 参数。加入下面两条规则，配方行用 Tab 缩进。

```makefile
$(BUILD)/trap_entry.o: kernel/trap_entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/trap.o: kernel/trap.c kernel/trap.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

给 `qemu` 和 `qemu-gdb` 的调用都加上 `-cpu $(QEMU_CPU)`。两个目标的 QEMU 命令首行应相同：

```makefile
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
```

<a id="verify-ch04"></a>

### 4.6　用串口和 GDB 验收

**动手练习：** 解释为什么中断路径不改返回 PC，以及 `ecall` 的加 4 为什么不能照搬到故障和压缩指令。

在仓库根目录执行。看到最后一行启动信息后，按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch04 qemu 2>&1 | tee evidence/ch04/serial.log
```

预期启动顺序如下：

```text
[boot] Cortex-Sigma reached S-mode
[trap] S-mode ecall returned
[timer] received 3 supervisor interrupts
[boot] assertions passed; entering idle
```

另开两个终端。终端一运行 `make -C source BUILD=../build/ch04 qemu-gdb`，终端二运行 `gdb-multiarch -q build/ch04/kernel.elf`。在 GDB 执行：

```gdb
set logging file evidence/ch04/gdb-traps.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
x/i $sepc
continue
p/x $scause
p/x $sepc
x/i $sepc
detach
set logging enabled off
quit
```

第一次断点处，`scause` 应为 `0x9`，`sepc` 指向 `ecall`。第二次应为 `0x8000000000000005`，`sepc` 指向等待过程中被打断的指令。脱离 GDB 后，让 QEMU 继续运行到串口打印三次中断的验收消息，再退出。

| 现象                             | 优先排查                                                                                        |
| -------------------------------- | ----------------------------------------------------------------------------------------------- |
| 只有 S 态启动消息                | 检查 `stvec`、`medeleg[9]` 和 `ecall` 分支对 `sepc` 的更新                              |
| `ecall` 已返回，等不到时钟中断 | 检查 QEMU 的 Sstc 开关、`menvcfg.STCE`、`mcounteren.TM`、`mideleg[5]` 和两级 S 态中断使能 |
| 第一次中断后反复卡在同一位置     | 对照 `stimecmp` 与 `time`，核对重新设定比较值的逻辑，还要检查时钟分支是否保留了原 `sepc`  |

本章示例已在 QEMU 10.2.1 上验证。GDB 分别读到 `scause=0x9` 和 `scause=0x8000000000000005`，串口输出了三次时钟中断的验收消息。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

