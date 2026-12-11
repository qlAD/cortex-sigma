<a id="lab-ch06"></a>

## 第 6 章　第一个独立用户程序与 ABI v0 冻结

> **动手入口：** [本章源码](../../../course/lessons/06-user-mode) · [手动验收](#verify-ch06) · 自动验收 `python3 -m tools.course verify 06`。先想一想：用户程序不能碰 UART，怎么打印？

第五章已经打开 Sv39。本章把一段独立链接的程序装进两张用户页，切到 U 态，再通过 `ecall` 返回 S 态打印字符和退出。完成后能够在 GDB 中看到异常来自 U 态，并读出系统调用的返回值。

### 6.1　冻结 ABI v0

```bash
mkdir -p source/abi source/user evidence/ch06
```

调用前把编号放入 `a7`、参数放入 `a0`，执行 `ecall`。能返回的调用通过 `a0` 返回结果，其他整数寄存器保持原值。调用号和返回值用下表约定，后续新增调用时保留这套编号及语义。

| 编号 | 调用        | `a0` 输入         | 结果                               |
| ---- | ----------- | ------------------- | ---------------------------------- |
| 1    | `putchar` | 字符，取低 8 位     | 输出成功后返回 0                   |
| 2    | `exit`    | 退出状态，取低 8 位 | 记录状态后停在内核，无返回         |
| 其他 | 未知调用    | 无                  | 返回有符号的 `-38`（`ENOSYS`） |

这版只有一个用户程序。退出后保留现场供检查，回收地址空间和调度下一个进程留给第 7 章。

**新增 `source/abi/syscall.h`**

```c
#ifndef CORTEX_ABI_SYSCALL_H
#define CORTEX_ABI_SYSCALL_H

#define ABI_SYS_PUTCHAR 1
#define ABI_SYS_EXIT 2
#define ABI_ENOSYS 38

#endif
```

### 6.2　独立构建用户 ELF

**新增 `source/user/hello.S`**

```asm
#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    sp, sp, -16
    li      t0, 0x5a
    sd      t0, 0(sp)

    li      a7, 127
    ecall
    li      t1, -ABI_ENOSYS
    bne     a0, t1, .Lfailed
    ld      t1, 0(sp)
    bne     t0, t1, .Lfailed
    addi    sp, sp, 16

    lla     s0, .Lmessage
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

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
.Lmessage:
    .asciz  "[user] hello; ABI v0 self-test passed\n"
```

程序先用调用号 127 验证 `-ENOSYS`，也用用户栈检查 `t0` 能跨系统调用保留下来。随后逐字输出消息。中途验证失败会以状态 1 退出。

**新增 `source/user/user.ld`**

```ld
OUTPUT_ARCH(riscv)
ENTRY(_user_start)

SECTIONS {
    . = 0x20000000;

    .text : {
        KEEP(*(.text.user))
        *(.rodata .rodata.*)
    }

    ASSERT(ADDR(.text) == _user_start, "user entry must start the image")
    ASSERT(SIZEOF(.text) <= 4096, "user image exceeds one page")
}
```

**新增 `source/kernel/user_image.S`**

```asm
    .section .rodata.user, "a", @progbits
    .globl user_image_start
    .globl user_image_end
user_image_start:
    .incbin USER_IMAGE
user_image_end:
```

构建顺序为 `hello.S → user.elf → user.bin → user_image.o → kernel.elf`。用户代码独立链接，有自己的入口地址。内核先把独立 ELF 的 `.text` 提取为平坦镜像，再把镜像作为只读字节嵌入。这样能先验证 U 态执行和 ABI，通用 ELF 装载留到后续章节。

### 6.3　建立用户代码、栈和保护页

| 用户虚拟地址              | 用途                              | 页表权限      |
| ------------------------- | --------------------------------- | ------------- |
| `0x20000000` 起的 4 KiB | 用户代码和只读字符串              | `U + R + X` |
| `0x20001000` 起的 4 KiB | 栈下方的保护页                    | 保持未映射    |
| `0x20002000` 起的 4 KiB | 用户栈，初始栈顶为 `0x20003000` | `U + R + W` |

在 `source/mm/vm.h` 中加入声明 `void vm_map_user_page(unsigned long va, void *pa, int executable);`。修改 `source/mm/vm.c`：

1. 在 PTE 枚举中加入 `PTE_U = 1u << 4,`。
2. 在 `extern char __kernel_rw_start[];` 后加入 `static unsigned long *active_root;`。
3. 在 `vm_init` 的 `KASSERT(actual == satp);` 后加入 `active_root = root;`。
4. 在文件末尾加入下面的映射函数。现有内核、UART 和测试别名映射仍保持原来的权限。

```c
void vm_map_user_page(unsigned long va, void *pa, int executable)
{
    KASSERT(active_root != 0);
    KASSERT(va >= PAGE_SIZE && va < (1ul << 38));
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(active_root, va, (unsigned long)pa, perm);
    __asm__ volatile ("sfence.vma zero, zero" ::: "memory");
}
```

**新增 `source/kernel/user.h`**

```c
#ifndef CORTEX_KERNEL_USER_H
#define CORTEX_KERNEL_USER_H

struct trap_frame;

_Noreturn void user_run(void);
void user_syscall(struct trap_frame *frame);

#endif
```

**新增 `source/kernel/user.c`**

```c
#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

#define USER_TEXT_VA  0x20000000ul
#define USER_STACK_VA 0x20002000ul

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top);

_Noreturn void user_run(void)
{
    unsigned char *text = page_alloc();
    void *stack = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;

    KASSERT(text != 0 && stack != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);
    for (unsigned long i = 0; i < size; ++i) {
        text[i] = user_image_start[i];
    }

    vm_map_user_page(USER_TEXT_VA, text, 1);
    vm_map_user_page(USER_STACK_VA, stack, 0);
    __asm__ volatile ("fence.i" ::: "memory");

    uart_puts("[user] entering U-mode\n");
    user_enter(USER_TEXT_VA, USER_STACK_VA + PAGE_SIZE);
}

void user_syscall(struct trap_frame *frame)
{
    static const char hex[] = "0123456789abcdef";
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return;

    case ABI_SYS_EXIT:
        uart_puts("[user] exit status=0x");
        uart_putc(hex[value >> 4]);
        uart_putc(hex[value & 0xfu]);
        uart_puts("\n");
        for (;;) {
            __asm__ volatile ("wfi");
        }

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return;
    }
}
```

内核通过物理页的恒等映射写入代码，再用 `fence.i` 同步本 hart 后续的取指。用户程序只能通过具备 `U` 位的映射访问自己的代码和栈；UART 仍由 S 态处理。

### 6.4　切换特权级并让陷阱回到内核栈

在 `source/boot/mstart.S` 写入 `medeleg` 的掩码中增加 `(1 << 8)`，保留原有 S 态 `ecall` 和缺页委托。用以下内容替换 `source/kernel/trap.h`：

```c
#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

#include <stddef.h>

struct trap_frame {
    unsigned long ra;
    unsigned long t[7];
    unsigned long a[8];
    unsigned long user_sp;
    unsigned long from_user;
};

_Static_assert(offsetof(struct trap_frame, a) == 64, "a0 offset");
_Static_assert(offsetof(struct trap_frame, user_sp) == 128, "user sp offset");
_Static_assert(offsetof(struct trap_frame, from_user) == 136, "origin offset");
_Static_assert(sizeof(struct trap_frame) == 144, "trap frame size");

void trap_init(void);
void trap_self_test(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);

#endif
```

用下方完整内容替换 `source/kernel/trap_entry.S`。进入 U 态前，`sscratch` 存内核栈指针。陷阱进入后先交换 `sp` 与 `sscratch`，因此在接触栈内存前已经切回内核栈。S 态执行期间保持 `sscratch=0`，S 态陷阱会把第一次交换立即撤回，再使用原栈。

```asm
    .section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    csrrw   sp, sscratch, sp
    bnez    sp, .Lfrom_user
    csrrw   sp, sscratch, sp
    addi    sp, sp, -144
    sd      t0,   8(sp)
    sd      zero, 128(sp)
    sd      zero, 136(sp)
    j       .Lsave

.Lfrom_user:
    addi    sp, sp, -144
    sd      t0,   8(sp)
    csrr    t0, sscratch
    sd      t0, 128(sp)
    li      t0, 1
    sd      t0, 136(sp)
    csrw    sscratch, zero

.Lsave:
    sd      ra,   0(sp)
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

    mv      a0, sp
    call    s_trap_dispatch

    ld      ra,   0(sp)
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
    ld      t0, 136(sp)
    beqz    t0, .Lreturn_supervisor

    ld      t0, 128(sp)
    csrw    sscratch, t0
    ld      t0,   8(sp)
    addi    sp, sp, 144
    csrrw   sp, sscratch, sp
    sret

.Lreturn_supervisor:
    ld      t0,   8(sp)
    addi    sp, sp, 144
    sret
    .size s_trap_entry, . - s_trap_entry

    .globl user_enter
    .type user_enter, @function
user_enter:
    csrci   sstatus, 2
    csrw    sepc, a0
    li      t0, ((1 << 8) | (1 << 5))
    csrc    sstatus, t0
    csrw    sscratch, sp
    mv      sp, a1

    .irp reg, ra,gp,tp,t0,t1,t2,t3,t4,t5,t6,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,a0,a1,a2,a3,a4,a5,a6,a7
    li      \reg, 0
    .endr
    sret
    .size user_enter, . - user_enter
```

`user_enter` 设置用户入口，清除 `sstatus.SPP` 后执行 `sret`，并清除传给用户的旧整数寄存器内容，保留刚设置的用户栈指针。返回型调用在陷阱帧中写入 `a0`，恢复寄存器后交换回用户栈，继续执行 `ecall` 之后的指令。 [RISC-V S 态架构规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

在 `source/kernel/trap.c` 中加入 `#include "user.h"`，在 `trap_init` 的第一行加入 `__asm__ volatile ("csrw sscratch, zero" ::: "memory");`，在原因码枚举中加入 `CAUSE_U_ECALL = 8,`，并把分发函数的签名改成 `void s_trap_dispatch(struct trap_frame *frame)`。在原有 S 态 `ecall` 分支之前加入下面的分支，保留原先的定时器和缺页处理。

```c
    if (cause == CAUSE_U_ECALL && frame->from_user != 0) {
        __asm__ volatile ("csrw sepc, %0" :: "r"(pc + 4) : "memory");
        user_syscall(frame);
        return;
    }
```

在 `source/kernel/main.c` 中加入 `#include "user.h"`。保留第五章的故障镜像分支，把最后的等待循环和它之前的 `[boot] assertions passed; entering idle` 输出替换为一次 `user_run();`。

### 6.5　接入构建并验收

在 `source/Makefile` 增加 `OBJCOPY := $(CROSS_COMPILE)objcopy`，把 `-march=rv64imac_zicsr` 改为 `-march=rv64imac_zicsr_zifencei`。在 `OBJECTS` 末尾追加 `$(BUILD)/user.o $(BUILD)/user_image.o`，给 `main.o` 和 `trap.o` 的依赖列表加上 `kernel/user.h`。加入以下规则，配方行以 Tab 开头。

```makefile
$(BUILD)/hello.o: user/hello.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/user.elf: $(BUILD)/hello.o user/user.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/user.ld $< -o $@

$(BUILD)/user.bin: $(BUILD)/user.elf
	$(OBJCOPY) -O binary --only-section=.text $< $@

$(BUILD)/user_image.o: kernel/user_image.S $(BUILD)/user.bin
	$(CC) $(ARCH_FLAGS) -DUSER_IMAGE='"$(BUILD)/user.bin"' -c $< -o $@

$(BUILD)/user.o: kernel/user.c kernel/user.h kernel/trap.h kernel/panic.h \
                 abi/syscall.h drivers/uart.h mm/page.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

<a id="verify-ch06"></a>

**动手练习：** 在汇编的消息中追加 `\n[user] my first program`，保留原通过行及换行。用新目录重建，验证退出前两行都出现。

先保存用户 ELF 的入口和装载信息，再运行 QEMU。看到退出状态后用 **Ctrl+A**、**X** 结束本轮。

```bash
make -C source BUILD=../build/ch06 all
riscv64-linux-gnu-readelf -h -lW build/ch06/user.elf > evidence/ch06/user-elf.log
make -C source BUILD=../build/ch06 qemu 2>&1 | tee evidence/ch06/serial.log
```

```text
[user] entering U-mode
[user] hello; ABI v0 self-test passed
[user] exit status=0x00
```

为验证第一次系统调用，在一个终端运行 `make -C source BUILD=../build/ch06 qemu-gdb`，在另一个终端运行 `gdb-multiarch -q build/ch06/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch06/gdb-user-abi.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8
continue
p/x $scause
p/x ($sstatus & 0x100)
p/x $a7
info registers sp
p/x $sepc
set $return_pc = $sepc + 4
hbreak *$return_pc
continue
p/x $a0
detach
set logging enabled off
quit
```

| 检查项        | 通过标准                                                       | 优先排查                                          |
| ------------- | -------------------------------------------------------------- | ------------------------------------------------- |
| 用户 ELF      | ELF 入口为 `0x20000000`                                      | `user.ld` 与 `USER_TEXT_VA` 是否一致          |
| 首次 U 态调用 | `scause=8`、`SPP=0`、`a7=0x7f`，分发时 `sp` 位于内核栈 | `medeleg[8]`、`user_enter`、`sscratch` 交换 |
| 未知调用返回  | 回到用户地址后，`a0=0xffffffffffffffda`                      | `sepc + 4`、陷阱帧 `a0` 偏移与汇编恢复顺序    |
| 完整串口流程  | 用户消息出现且退出状态为 `0x00`                              | 用户页的 `U/R/W/X` 权限、镜像复制和 `fence.i` |

GDB 脱离后，让 QEMU 继续到打印退出状态，随后退出。上述操作从内核 ELF 读取调试符号，停在 S 态分发器时，直接读用户页可能被页权限挡住。这里读取 `sepc`，用户指令与地址通过 `riscv64-linux-gnu-objdump -d build/ch06/user.elf` 对照。

本章示例实测的用户 ELF 入口是 `0x20000000`。GDB 读到 `scause=8`、`SPP=0`，并在返回用户态后读到 `a0=0xffffffffffffffda`。串口输出用户消息与退出状态 `0x00`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

