<a id="lab-ch03"></a>

## 第 3 章　串口、断言与 GDB

> **动手入口：** [本章源码](../../../course/lessons/03-uart) · [手动验收](#verify-ch03) · 自动验收 `python3 -m tools.course verify 03`。先想一想：怎样区分「安静」和「故障」？

第二章已经能在 QEMU 中从 M 态进入 `s_main`。本章为这条启动链加上三种观察手段：串口显示正常进度，断言在条件失败时打印出错位置，GDB 在启动指令处停下来检查寄存器和内存。

| 完成项       | 可观察结果                                                        |
| ------------ | ----------------------------------------------------------------- |
| 串口轮询发送 | 正常镜像输出 S 态启动消息和进入等待循环的消息                     |
| 内核断言     | 故障测试镜像输出断言表达式、文件和行号，随后停止推进              |
| GDB 远程调试 | 在 `_start`、`s_main` 和 `uart_puts` 命中断点，读出启动标记 |

### 3.1　准备串口和断言构建

在 Ubuntu 的项目根目录执行。正常启动与断言测试各用自己的构建目录，可以分别重跑。

```bash
mkdir -p source/drivers evidence/ch03
```

### 3.2　通过 UART 输出第一行消息

QEMU `virt` 的 UART0 是映射到 `0x10000000` 的 16550 兼容设备。C 代码通过 `volatile` 字节指针读写设备寄存器。发送一个字符前，先轮询线路状态寄存器 `LSR` 的第 5 位，等发送保持寄存器腾空后再写入。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html) · [QEMU virt 的 UART 定义](https://github.com/qemu/qemu/blob/v10.2.0/hw/riscv/virt.c)

| 偏移         | 寄存器                        | 本章用途                                                                  |
| ------------ | ----------------------------- | ------------------------------------------------------------------------- |
| `0`、`1` | `THR`、`IER` 或分频锁存器 | 由 `LCR` 的 `DLAB` 位选择。平时发送字符和控制中断，初始化时写入分频值 |
| `2`        | `FCR`                       | 启用并清空 FIFO                                                           |
| `3`        | `LCR`                       | 切换 `DLAB` 并选择 8N1                                                  |
| `5`        | `LSR`                       | 检查发送保持寄存器是否为空                                                |

**新增 `source/drivers/uart.h`**

```c
#ifndef CORTEX_DRIVERS_UART_H
#define CORTEX_DRIVERS_UART_H

void uart_init(void);
void uart_putc(char ch);
void uart_puts(const char *text);

#endif
```

**新增 `source/drivers/uart.c`**

```c
#include "uart.h"

enum {
    UART0_BASE = 0x10000000u,
    UART_THR = 0,
    UART_IER = 1,
    UART_DLL = 0,
    UART_DLM = 1,
    UART_FCR = 2,
    UART_LCR = 3,
    UART_LSR = 5,
};

enum {
    UART_LCR_8N1 = 0x03,
    UART_LCR_DLAB = 0x80,
    UART_FCR_ENABLE_CLEAR = 0x07,
    UART_LSR_THR_EMPTY = 1u << 5,
    UART_DIVISOR_115200 = 2,
};

static volatile unsigned char *const uart0 =
    (volatile unsigned char *)UART0_BASE;

void uart_init(void)
{
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_IER] = 0;
    uart0[UART_LCR] = UART_LCR_DLAB | UART_LCR_8N1;
    uart0[UART_DLL] = UART_DIVISOR_115200;
    uart0[UART_DLM] = 0;
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_FCR] = UART_FCR_ENABLE_CLEAR;
}

void uart_putc(char ch)
{
    while ((uart0[UART_LSR] & UART_LSR_THR_EMPTY) == 0) {
    }
    uart0[UART_THR] = (unsigned char)ch;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text++);
    }
}
```

这里的分频值按 UART 输入时钟 `3 686 400 Hz` 和 16 倍采样计算，`3 686 400 / (16 × 115 200) = 2`。写完分频之后清除 `DLAB`，随后对偏移 `0` 的写入才会送到发送寄存器。驱动关闭串口中断，本章只使用轮询发送。

**第一次更新 `source/kernel/main.c`**

```c
#include "boot.h"
#include "../drivers/uart.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

在 `source/Makefile` 中，将 `OBJECTS` 改为：

```makefile
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
	$(BUILD)/uart.o
```

将 `main.o` 规则替换为下面的规则，并紧接着加入 `uart.o` 规则：

```makefile
$(BUILD)/main.o: kernel/main.c kernel/boot.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

在仓库根目录运行 `make -C source qemu`。看到 `[boot] Cortex-Sigma reached S-mode` 后，先按 **Ctrl+A**，松开再按 **X** 退出 QEMU。现在可以独立提交串口这一步。

```bash
git add -- source/Makefile source/drivers/uart.h \
  source/drivers/uart.c source/kernel/main.c
git diff --cached --check
git commit -m "feat(ch03): 输出 S 态启动串口日志"
```

### 3.3　加入内核断言和独立的故障测试

`KASSERT` 在给定条件为假时调用 `panic_at`，把表达式文字、源文件名和行号写到串口，然后停在等待循环。这个断言用于内核主动检查条件，CPU 异常的入口与分发在第 4 章实现。故障示例在串口初始化完成之后触发，以便能看到诊断。

**新增 `source/kernel/panic.h`**

```c
#ifndef CORTEX_KERNEL_PANIC_H
#define CORTEX_KERNEL_PANIC_H

_Noreturn void panic_at(const char *file, unsigned int line,
                        const char *condition);

#define KASSERT(condition) \
    do { \
        if (!(condition)) { \
            panic_at(__FILE__, __LINE__, #condition); \
        } \
    } while (0)

#endif
```

**新增 `source/kernel/panic.c`**

```c
#include "panic.h"
#include "../drivers/uart.h"

static void print_line_number(unsigned int line)
{
    char digits[10];
    unsigned int count = 0;

    do {
        digits[count++] = (char)('0' + line % 10u);
        line /= 10u;
    } while (line != 0u);

    while (count != 0u) {
        uart_putc(digits[--count]);
    }
}

_Noreturn void panic_at(const char *file, unsigned int line,
                        const char *condition)
{
    uart_puts("[panic] assertion failed: ");
    uart_puts(condition);
    uart_puts(" at ");
    uart_puts(file);
    uart_putc(':');
    print_line_number(line);
    uart_puts("\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

**再次更新 `source/kernel/main.c`**

```c
#include "boot.h"
#include "panic.h"
#include "../drivers/uart.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    KASSERT(boot_stage == BOOT_STAGE_S_READY);
#if CORTEX_PANIC_TEST
    KASSERT(0 && "ch03 forced panic");
#endif
    uart_puts("[boot] assertions passed; entering idle\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

继续更新 `source/Makefile`。将这两个可覆盖变量放到 `CPUS ?= 1` 之后，再用下方声明替换 `OBJECTS` 和 `.PHONY`。

```makefile
PANIC_TEST ?= 0
GDB_PORT ?= 1234
```

```makefile
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
	$(BUILD)/uart.o $(BUILD)/panic.o

.PHONY: all qemu qemu-gdb
```

替换 `main.o` 规则，保留上一步的 `uart.o` 规则，并加入 `panic.o` 规则：

```makefile
$(BUILD)/main.o: kernel/main.c kernel/boot.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PANIC_TEST=$(PANIC_TEST) -c $< -o $@

$(BUILD)/panic.o: kernel/panic.c kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

将下面的目标添加到文件末尾：

```makefile
qemu-gdb: $(KERNEL)
	$(QEMU) -machine virt -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic -S -gdb tcp:127.0.0.1:$(GDB_PORT)
```

<a id="verify-ch03"></a>

### 3.4　分别验证正常启动和断言失败

**动手练习：** 对比断在 `s_main` 和等待一行串口消息；串口驱动本身卡住时，哪种能定位进度？脱离后退出 QEMU。连不上时先查 QEMU 是否按调试模式启动、本机回环端口 1234 是否空闲，不要用旧 ELF 的符号。

以下两条命令在仓库根目录依次运行。每次看到预期结果后，用 **Ctrl+A**、**X** 退出 QEMU，再运行下一条。

```bash
make -C source qemu 2>&1 | tee evidence/ch03/serial-normal.log
make -C source BUILD=../build/ch03-panic PANIC_TEST=1 qemu \
  2>&1 | tee evidence/ch03/serial-panic.log
```

正常镜像应先打印 S 态消息，再打印 `[boot] assertions passed; entering idle`。故障测试镜像应先打印 S 态消息，随后出现 `[panic] assertion failed: 0 && "ch03 forced panic" at kernel/main.c:` 和实际行号，之后应停住。这里用单独的 `BUILD` 路径编译故障镜像，因为 Make 按文件时间判断是否重编，仅修改 `PANIC_TEST` 可能复用旧的 `main.o`。

### 3.5　用 GDB 检查启动路径

**终端一**在项目根目录启动等待调试的 QEMU。终端此时通常没有启动消息，因为 `-S` 会暂停客户机，等待 GDB 控制执行。调试端口绑定在本机回环地址。 [QEMU 的 GDB 调试文档](https://www.qemu.org/docs/master/system/gdb.html)

```bash
cd ~/cortex-sigma
make -C source qemu-gdb
```

**终端二**从同一项目根目录加载这次构建的正常镜像，避免调试符号和客户机镜像错配。

```bash
cd ~/cortex-sigma
gdb-multiarch -q build/kernel.elf
```

在 GDB 提示符中逐条输入以下命令。用 `hbreak *符号` 将断点放在函数或入口的第一条指令。两次 `continue` 会分别停在 `_start` 和 `s_main`。

```gdb
set logging file evidence/ch03/gdb-boot.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *_start
hbreak *s_main
continue
x/4i $pc
info registers pc
continue
info registers pc sp
p/x $mepc
x/wx &boot_stage
hbreak *uart_puts
continue
x/wx &boot_stage
detach
set logging enabled off
quit
```

| 停点                     | 预期结果                                                          |
| ------------------------ | ----------------------------------------------------------------- |
| `_start`               | `pc` 为 `0x80000000`                                          |
| `s_main` 第一条指令    | `pc` 与 `mepc` 一致，`sp` 指向启动栈，`boot_stage` 仍为零 |
| 第一次进入 `uart_puts` | `boot_stage` 已写成 `0x53324f4b`                              |

`detach` 会让 QEMU 中的内核继续执行。回到终端一，看到正常日志后按 **Ctrl+A**、**X** 退出。如果端口 1234 已被占用，在启动 QEMU 时用 `make -C source GDB_PORT=1235 qemu-gdb`，同时把 GDB 的连接端口改为 1235。

本章示例实测在 `0x80000000` 命中 `_start`，进入 `s_main` 时 `mepc` 为 `0x80000098`，启动标记为零。到达 `uart_puts` 时，标记已变为 `0x53324f4b`。断言测试输出了 `kernel/main.c:15`。重新构建时，地址和行号以实际输出为准。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

