<a id="lab-ch02"></a>

## 第 2 章　六个文件启动 RISC-V 内核：从 M 态到 S 态入口

> **动手入口：** [本章源码](../../../course/lessons/02-boot) · [手动验收](#verify-ch02) · 自动验收 `python3 -m tools.course verify 02`。先想一想：谁先于 `s_main` 运行？

本章在 QEMU 的 RISC-V `virt` 虚拟机上启动 Cortex-Σ。你将生成一个可装载的 ELF，让 hart 0 从汇编入口建立运行环境，再用 `mret` 进入 S 态的 C 函数。通过标准是入口函数确实运行，且能从客户机物理内存读出它写入的启动标记。

| 本章起点                             | 本章终点                                             |
| ------------------------------------ | ---------------------------------------------------- |
| 第一章的目录骨架和交叉工具链已就绪   | `build/kernel.elf` 可由 QEMU 装载                  |
| 学习仓库已完成第 1 章 | 单 hart 从 `_start` 经 `m_start` 进入 `s_main` |
| 内核尚无自己的输出通道               | 用 QEMU 指令日志和内存检查验证首启                   |

### 2.1　准备启动文件骨架

顺做时，在自己的学习仓库中准备启动文件的目录。

```bash
mkdir -p source/boot source/kernel
```

按下列路径创建六个文件。后面的代码块给出每个文件的完整内容。

```text
source/
├── Makefile
├── linker.ld
├── boot/
│   ├── entry.S
│   └── mstart.S
└── kernel/
    ├── boot.h
    └── main.c
```

启动路径为 **QEMU 复位 ROM → `_start` → `m_start` → `mret` → `s_main`**。本章用 `-bios none` 跳过 OpenSBI，由自己的代码接手 M 态初始化。QEMU 的 `virt` 机器把 RAM 起点放在 `0x80000000`，本章将 ELF 的第一条指令链接到这里。这个地址属于本章的虚拟机约定。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html) · [QEMU virt 启动实现](https://github.com/qemu/qemu/blob/v10.2.0/hw/riscv/virt.c)

### 2.2　约定构建产物和装载地址

**文件 1 · `source/Makefile`**

用第一章安装的交叉 GCC 同时编译 C 和汇编，输出集中在仓库根目录的 `build/`。下面各条构建规则的配方行以 Tab 开头。

```makefile
CROSS_COMPILE ?= riscv64-linux-gnu-
QEMU ?= qemu-system-riscv64
CPUS ?= 1

CC := $(CROSS_COMPILE)gcc
BUILD := ../build
KERNEL := $(BUILD)/kernel.elf
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o

ARCH_FLAGS := -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
	-fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax -T linker.ld

.PHONY: all qemu
.DELETE_ON_ERROR:

all: $(KERNEL)

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: boot/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/mstart.o: boot/mstart.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/main.o: kernel/main.c kernel/boot.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL)
	$(QEMU) -machine virt -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic
```

`-ffreestanding` 告诉编译器这是裸机环境，`-nostdlib` 让链接器跳过宿主程序使用的启动文件与标准库。`-mcmodel=medany` 允许代码用 PC 相对寻址访问附近的符号。启动代码尚未初始化 `gp`，因此这里关闭小数据优化和链接松弛，避免生成依赖 `gp` 的访问。

**文件 2 · `source/linker.ld`**

让复位后最先执行的 `.text.boot` 位于镜像开头。ELF 使用一个可读可执行的装载段和一个可读可写的装载段。启动栈放在 `.bss` 之后，汇编可以按链接器给出的边界清零 `.bss`。

```ld
OUTPUT_ARCH(riscv)
ENTRY(_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x80000000;

    .text : {
        KEEP(*(.text.boot))
        *(.text .text.*)
    } :text

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } :text

    . = ALIGN(0x1000);

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } :data

    .bss ALIGN(8) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } :data

    .stack ALIGN(16) (NOLOAD) : {
        . += 4096;
        __stack_top = .;
    } :data
}
```

`ENTRY(_start)` 设置 ELF 头中的入口地址，`KEEP(*(.text.boot))` 把入口代码排在最前面。`__stack_top` 是 4 KiB 启动栈的高地址端，因为栈向低地址增长。链接段的读写执行标志描述 ELF 的装载布局。运行阶段的访问权限还要由 PMP 或后续的页表负责。

### 2.3　从复位入口进入 S 态

**文件 3 · `source/boot/entry.S`**

读取 `mhartid`，只让 hart 0 取得启动栈并清理 `.bss`。其他 hart 直接进入等待循环。临时 M 态陷阱入口也指向这个循环，方便从 QEMU 日志判断是否在启动阶段发生了意外陷阱。

```asm
    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    t0, mhartid
    bnez    t0, m_park

    lla     sp, __stack_top
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lbss_done
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lbss_done:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park
```

**文件 4 · `source/boot/mstart.S`**

在 M 态配置地址转换、物理访问和下一跳，再执行 `mret`。

```asm
    .equ MSTATUS_MPP_MASK, (3 << 11)
    .equ MSTATUS_MPP_S,    (1 << 11)
    .equ MSTATUS_MPIE,     (1 << 7)
    .equ MSTATUS_SIE,      (1 << 1)
    .equ PMP_TOR_RWX,      0x0f

    .section .text, "ax", @progbits
    .balign 4
    .globl m_start
    .type m_start, @function
m_start:
    csrw    satp, zero
    csrw    medeleg, zero
    csrw    mideleg, zero

    li      t0, -1
    csrw    pmpaddr0, t0
    li      t0, PMP_TOR_RWX
    csrw    pmpcfg0, t0

    csrr    t0, mstatus
    li      t1, (MSTATUS_MPP_MASK | MSTATUS_MPIE | MSTATUS_SIE)
    not     t1, t1
    and     t0, t0, t1
    li      t1, MSTATUS_MPP_S
    or      t0, t0, t1
    csrw    mstatus, t0

    lla     t0, s_main
    csrw    mepc, t0
    mret
    .size m_start, . - m_start
```

| 设置                                   | 启动时的作用                                                                              |
| -------------------------------------- | ----------------------------------------------------------------------------------------- |
| `satp = 0`                           | 使用 Bare 模式，本章按物理地址访问内存。                                                  |
| `medeleg = mideleg = 0`              | 本章暂不把陷阱委托给 S 态，第 4 章再接入 S 态陷阱入口。                                   |
| PMP 条目 0                             | 用 TOR 模式给启动所需的物理地址范围放开读、写、执行。这里采用宽范围配置，只用于教学首启。 |
| `mstatus.MPP = S`、`mepc = s_main` | 指定 `mret` 降到 S 态，并从 `s_main` 继续执行。                                       |

只写 `mepc` 会留下特权级未切换的问题。`mret` 同时使用 `MPP` 和 `mepc`，分别决定接下来在哪个特权级、从哪个地址执行。 [RISC-V 特权架构规范](https://docs.riscv.org/reference/isa/_attachments/riscv-privileged.pdf)

### 2.4　留下可检查的 S 态标记

**文件 5 · `source/kernel/boot.h`**

```c
#ifndef CORTEX_KERNEL_BOOT_H
#define CORTEX_KERNEL_BOOT_H

#define BOOT_STAGE_S_READY 0x53324f4bu

extern volatile unsigned int boot_stage;

_Noreturn void s_main(void);

#endif
```

**文件 6 · `source/kernel/main.c`**

```c
#include "boot.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

`boot_stage` 位于 `.bss`，由 `_start` 初始化为零。进入 `s_main` 后，C 代码把它改为 `0x53324f4b`。使用 `volatile` 保留这次可从虚拟机外部观察的写入。写完后 hart 进入等待循环，因此终端没有内核文字输出是本章的预期现象。

<a id="verify-ch02"></a>

### 2.5　构建、启动和取证

**动手练习：** 改 `source/kernel/boot.h` 里的标志常量，用新的 `BUILD` 重跑并读内存。标志应跟着变化；运行参考检查前恢复原值或把练习留在独立分支。结果仍为零时检查本轮 ELF、物理地址、`mepc` 和 PMP。单是没有串口输出，在本课是正常的。

在仓库根目录执行：

```bash
mkdir -p evidence/ch02
make -C source all
riscv64-linux-gnu-readelf -h -lW build/kernel.elf > evidence/ch02/elf-layout.log
riscv64-linux-gnu-nm -n build/kernel.elf > evidence/ch02/kernel-symbols.log
riscv64-linux-gnu-objdump -d build/kernel.elf > evidence/ch02/kernel-disasm.log
grep -E ' (_start|m_start|s_main|boot_stage)$' evidence/ch02/kernel-symbols.log
```

在 `elf-layout.log` 中确认目标为 RISC-V，入口为 `0x80000000`。记下最后一条命令显示的 `boot_stage` 地址，下一步要检查这块物理内存。

用 QEMU 监视器启动同一个 ELF，同时记录启动指令块和异常。

```bash
qemu-system-riscv64 -machine virt -bios none -kernel build/kernel.elf \
  -m 128M -smp 1 -display none -serial none -monitor stdio \
  -d in_asm,int -D evidence/ch02/qemu-boot.log
```

等 QEMU 出现 `(qemu)` 提示符后，输入下面的监视器命令。将 `0x地址` 换成上一步读到的十六进制地址，例如符号表显示 `0000000080001000` 时填 `0x80001000`。

```text
stop
info registers
xp /1wx 0x地址
quit
```

`stop` 暂停客户机，`info registers` 显示当前寄存器，`xp /1wx` 从指定物理地址读出一个 32 位十六进制字。记录实际读取结果，再用 `kernel-disasm.log` 对照 QEMU 日志中的地址。日志应该能看到 `mret` 所在指令块和 `s_main` 对应的后续指令块，寄存器中的 PC 应落在入口函数的等待循环附近。

| 检查项         | 通过标准                                                                                  | 优先排查                                                           |
| -------------- | ----------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| ELF 装载       | 入口为 `0x80000000`，符号表可找到 `_start`、`m_start`、`s_main` 和 `boot_stage` | 交叉编译前缀、链接脚本、`.text.boot` 顺序                        |
| 特权级切换     | 日志中先看到 `mret`，随后匹配到 `s_main` 的指令地址                                   | `mepc`、`MPP`、PMP 及日志中的异常记录                          |
| C 入口实际运行 | `xp /1wx` 读到 `0x53324f4b`                                                           | 符号地址是否来自本次 ELF、客户机是否已运行、PC 是否进入 `m_park` |

书中这版代码在 QEMU 10.2.1 上实测读到 `0000000080001000: 0x53324f4b`。当时 `mepc` 为 `0x80000098`，与符号表里的 `s_main` 一致。重新构建后以当前符号表和监视器的读数为准。

在 `evidence/ch02/` 保存 ELF 布局、符号表、反汇编、QEMU 原始日志和监视器读数。文件内容和监视器读数来自本轮实际执行。仅构建成功时，验收只能记到 ELF 产出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

