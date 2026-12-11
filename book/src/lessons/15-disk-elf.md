# 第五篇　Shell、验收与性能

<a id="lab-ch15"></a>

## 第 15 章　终端、自研 Shell 与磁盘 ELF 加载

> **动手入口：** [本章源码](../../../course/lessons/15-disk-elf) · [手动验收](#verify-ch15) · 自动验收 `python3 -m tools.course verify 15`。先想一想：不重新链接内核，怎么运行另一个程序？

第十四章接通了 CortexFS 的文件调用。本章在串口上提供一个可交互的 S 态 Shell，通过 `ls` 查看磁盘目录、`cat` 读取文本、`run` 加载独立 ELF。程序在 U 态运行，退出后回到同一个提示符，可以再次从磁盘加载。Shell 本身留在 S 态，后续可以再用相同的加载机制启动用户态 Shell。

### 15.1　约定交互

```bash
mkdir -p evidence/ch15
```

| 命令           | 行为                                                    |
| -------------- | ------------------------------------------------------- |
| `help`       | 打印本章命令                                            |
| `ls`         | 列出 CortexFS 根目录的文件名                            |
| `cat 文件名` | 以访客身份读取文件                                      |
| `run 文件名` | 同样检查读取权限，加载受限格式的 RV64 ELF，并报告退出码 |
| `quit`       | 停止 Shell，QEMU 仍由宿主退出                           |

本章只接受不带空格的根目录文件名。以专用构建参数 `SHELL_DEMO=1` 进入 Shell。第十四章的文件和换页验收仍使用原来模式。

### 15.2　打开 UART 接收并枚举根目录

在 `source/drivers/uart.h` 加入 `int uart_getc(void);`，在 `source/drivers/uart.c` 末尾加入：

```c
int uart_getc(void)
{
    if ((uart0[UART_LSR] & 1u) == 0) {
        return -1;
    }
    return uart0[UART_THR];
}
```

16550 在 `DLAB=0` 时从偏移 0 读接收保持寄存器，向偏移 0 写发送保持寄存器。读之前检查线路状态寄存器的第 0 位，避免无输入时误读。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html)

在 `source/fs/fs.h` 加入 `int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1]);`，在 `source/fs/fs.c` 末尾加入：

```c
int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1])
{
    if (!mounted || cursor == 0 || name == 0) {
        return FS_ERR_INVALID;
    }
    while (*cursor < INODE_COUNT) {
        const struct fs_dirent *entry = &root[(*cursor)++];
        if (entry->inode_no != 0) {
            copy_bytes((uint8_t *)name, (const uint8_t *)entry->name,
                       FS_NAME_MAX + 1);
            return 1;
        }
    }
    return 0;
}
```

枚举只返回文件名。实际读取内容时仍走 `fs_read` 的 inode 权限检查，因此列得出文件名也可能读不到内容。

### 15.3　从 CortexFS 加载受限 ELF64

本章 ELF 必须是小端 RV64 的 `ET_EXEC`，恰有两个页对齐的 `PT_LOAD`，一个代码段（RX）和一个数据段（RW）。两者分别位于 `USER_TEXT_VA` 与 `USER_SHARED_VA`，单段最多占一页。检查 ELF 头、文件范围、装载地址和权限之后，读取每个段的 `p_filesz`，页内剩余区域保留分配器的零值。入口必须位于文件中有内容的 RX 段内。这里仍使用本书的固定用户虚拟地址，ELF 文件名与磁盘镜像才是实际运行时的输入。 [ELF gABI 程序头规范](https://gabi.xinuos.com/elf/08-pheader.html)

**新增 `source/kernel/elf_load.h`**

```c
#ifndef CORTEX_KERNEL_ELF_LOAD_H
#define CORTEX_KERNEL_ELF_LOAD_H

#include <stdint.h>

enum { ELF_INVALID = -20, ELF_NO_MEMORY = -21 };

struct loaded_elf {
    unsigned long *root;
    unsigned long entry;
    unsigned long stack_top;
};

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image);
void elf_release(struct loaded_elf *image);

#endif
```

**新增 `source/kernel/elf_load.c`**

```c
#include "elf_load.h"
#include "../fs/fs.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { ELF_EXEC = 2, ELF_RISCV = 243, ELF_LOAD = 1 };
enum { ELF_X = 1, ELF_W = 2, ELF_R = 4 };

struct elf_header {
    unsigned char ident[16];
    uint16_t type, machine;
    uint32_t version;
    uint64_t entry, phoff, shoff;
    uint32_t flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

struct elf_segment {
    uint32_t type, flags;
    uint64_t offset, va, pa, filesz, memsz, align;
};

_Static_assert(sizeof(struct elf_header) == 64, "ELF64 header");
_Static_assert(sizeof(struct elf_segment) == 56, "ELF64 program header");

static int read_exact(const char *name, uint32_t uid, uint64_t offset,
                      void *dest, uint32_t len)
{
    int n = fs_read(name, uid, (uint32_t)offset, dest, len);
    return n < 0 ? n : (uint32_t)n == len ? FS_OK : ELF_INVALID;
}

static int valid_header(const struct elf_header *h, uint32_t size)
{
    return h->ident[0] == 0x7f && h->ident[1] == 'E' &&
           h->ident[2] == 'L' && h->ident[3] == 'F' &&
           h->ident[4] == 2 && h->ident[5] == 1 && h->ident[6] == 1 &&
           h->type == ELF_EXEC && h->machine == ELF_RISCV && h->version == 1 &&
           h->ehsize == sizeof(*h) && h->phentsize == sizeof(struct elf_segment) &&
           h->phnum == 2 && h->phoff >= sizeof(*h) &&
           h->phoff <= size && 2 * sizeof(struct elf_segment) <= size - h->phoff;
}

static int valid_segment(const struct elf_segment *p, uint32_t size)
{
    return p->type == ELF_LOAD && p->align == PAGE_SIZE &&
           (p->va & (PAGE_SIZE - 1)) == 0 &&
           (p->offset & (PAGE_SIZE - 1)) == 0 &&
           p->memsz > 0 && p->memsz <= PAGE_SIZE && p->filesz <= p->memsz &&
           p->offset <= size && p->filesz <= size - p->offset;
}

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image)
{
    struct fs_info info;
    int rc = fs_stat(name, &info);
    if (rc != FS_OK) {
        return rc;
    }
    rc = fs_check_access(name, uid, FS_ACCESS_READ);
    if (rc != FS_OK) {
        return rc;
    }

    struct elf_header h;
    rc = read_exact(name, uid, 0, &h, sizeof(h));
    if (rc != FS_OK) {
        return rc;
    }
    if (!valid_header(&h, info.size)) {
        return ELF_INVALID;
    }

    struct elf_segment segments[2];
    rc = read_exact(name, uid, h.phoff, segments, sizeof(segments));
    if (rc != FS_OK) {
        return rc;
    }
    const struct elf_segment *code = 0;
    const struct elf_segment *data = 0;
    for (unsigned int i = 0; i < 2; ++i) {
        const struct elf_segment *p = &segments[i];
        if (!valid_segment(p, info.size)) {
            return ELF_INVALID;
        }
        if (p->va == USER_TEXT_VA && p->flags == (ELF_R | ELF_X) && code == 0) {
            code = p;
        } else if (p->va == USER_SHARED_VA && p->flags == (ELF_R | ELF_W) &&
                   data == 0) {
            data = p;
        } else {
            return ELF_INVALID;
        }
    }
    if (code == 0 || data == 0 || (h.entry & 1) != 0 ||
        h.entry < code->va || h.entry - code->va >= code->filesz) {
        return ELF_INVALID;
    }

    void *pages[3] = {0, 0, 0};
    for (unsigned int i = 0; i < 3; ++i) {
        pages[i] = page_alloc();
        if (pages[i] == 0) {
            rc = ELF_NO_MEMORY;
            goto failed;
        }
    }
    rc = read_exact(name, uid, code->offset, pages[0], (uint32_t)code->filesz);
    if (rc != FS_OK) {
        goto failed;
    }
    if (data->filesz != 0) {
        rc = read_exact(name, uid, data->offset, pages[1], (uint32_t)data->filesz);
        if (rc != FS_OK) {
            goto failed;
        }
    }

    image->root = vm_space_create();
    vm_space_map_user(image->root, USER_TEXT_VA, pages[0], 1);
    vm_space_map_user(image->root, USER_SHARED_VA, pages[1], 0);
    vm_space_map_user(image->root, USER_STACK_A_VA, pages[2], 0);
    image->entry = h.entry;
    image->stack_top = USER_STACK_A_VA + PAGE_SIZE;
    __asm__ volatile ("fence.i" ::: "memory");
    return FS_OK;

failed:
    for (unsigned int i = 0; i < 3; ++i) {
        if (pages[i] != 0) {
            page_free(pages[i]);
        }
    }
    return rc;
}

void elf_release(struct loaded_elf *image)
{
    vm_activate(0);
    vm_space_unmap_stack(image->root, USER_STACK_A_VA);
    vm_space_destroy(image->root);
    image->root = 0;
}
```

加载期间通过物理页的恒等映射复制字节，U 态则通过新的用户映射访问。返回后先切回内核根表、再撤销栈页，最后由既有 `vm_space_destroy` 释放剩余的代码页、数据页和私有页表。

### 15.4　实现终端和可返回的 U 态调用

**新增 `source/kernel/shell.h`**

```c
#ifndef CORTEX_KERNEL_SHELL_H
#define CORTEX_KERNEL_SHELL_H

struct trap_frame;

_Noreturn void shell_run(void);
int shell_user_active(void);
unsigned long shell_user_trap(struct trap_frame *frame, unsigned long cause,
                              unsigned long pc);

#endif
```

**新增 `source/kernel/shell.c`**

```c
#include "shell.h"
#include "elf_load.h"
#include "panic.h"
#include "trap.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../fs/fs.h"
#include "../mm/vm.h"

enum { LINE_MAX = 64, VISITOR_UID = 1001 };
static int app_running;

extern unsigned long shell_enter(unsigned long entry, unsigned long stack_top);
extern void shell_user_return(void);

static void put_byte(char ch)
{
    if (ch == '\n') {
        uart_putc('\r');
    }
    uart_putc(ch);
}

static int read_line(char line[LINE_MAX])
{
    static int skip_lf;
    unsigned int len = 0;
    int overflow = 0;

    for (;;) {
        int ch = uart_getc();
        if (ch < 0) {
            continue;
        }
        if (skip_lf) {
            skip_lf = 0;
            if (ch == '\n') {
                continue;
            }
        }
        if (ch == '\r' || ch == '\n') {
            skip_lf = ch == '\r';
            line[len] = '\0';
            put_byte('\n');
            return overflow ? -1 : 0;
        }
        if (ch == '\b' || ch == 127) {
            if (len > 0 && !overflow) {
                --len;
                uart_puts("\b \b");
            }
        } else if (ch >= 32 && ch <= 126) {
            if (len + 1 < LINE_MAX && !overflow) {
                line[len++] = (char)ch;
                uart_putc((char)ch);
            } else {
                overflow = 1;
            }
        }
    }
}

static int equal(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static void print_error(int rc)
{
    if (rc == FS_ERR_NOT_FOUND) {
        uart_puts("file not found\n");
    } else if (rc == FS_ERR_DENIED) {
        uart_puts("permission denied\n");
    } else if (rc == ELF_INVALID) {
        uart_puts("invalid ELF\n");
    } else if (rc == ELF_NO_MEMORY) {
        uart_puts("out of memory\n");
    } else {
        uart_puts("file operation failed\n");
    }
}

static void list_files(void)
{
    unsigned int cursor = 0;
    char name[FS_NAME_MAX + 1];
    int rc;
    while ((rc = fs_next_name(&cursor, name)) > 0) {
        uart_puts(name);
        put_byte('\n');
    }
    if (rc < 0) {
        print_error(rc);
    }
}

static void cat_file(const char *name)
{
    char buf[128];
    uint32_t offset = 0;
    for (;;) {
        int n = fs_read(name, VISITOR_UID, offset, buf, sizeof(buf));
        if (n <= 0) {
            if (n < 0) {
                print_error(n);
            }
            return;
        }
        for (int i = 0; i < n; ++i) {
            put_byte(buf[i]);
        }
        offset += (uint32_t)n;
    }
}

static void run_file(const char *name)
{
    static const char hex[] = "0123456789abcdef";
    struct loaded_elf image;
    int rc = elf_load(name, VISITOR_UID, &image);
    if (rc != FS_OK) {
        print_error(rc);
        return;
    }

    uart_puts("[shell] loaded from disk: ");
    uart_puts(name);
    put_byte('\n');
    vm_activate(image.root);
    app_running = 1;
    unsigned int status = shell_enter(image.entry, image.stack_top) & 0xffu;
    app_running = 0;
    elf_release(&image);
    uart_puts("[shell] exit=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 15u]);
    put_byte('\n');
}

int shell_user_active(void)
{
    return app_running;
}

unsigned long shell_user_trap(struct trap_frame *frame, unsigned long cause,
                              unsigned long pc)
{
    if (cause == 8 && frame->a[7] != ABI_SYS_EXIT) {
        if (frame->a[7] == ABI_SYS_PUTCHAR) {
            put_byte((char)(frame->a[0] & 0xffu));
            frame->a[0] = 0;
        } else {
            frame->a[0] = (unsigned long)-ABI_ENOSYS;
        }
        return pc + 4;
    }

    if (cause != 8) {
        uart_puts("[shell] user trap\n");
        frame->a[0] = 0x80;
    }
    frame->from_user = 0;
    __asm__ volatile ("csrc sstatus, %0\n\tcsrs sstatus, %1"
                      :: "r"(0x22ul), "r"(0x100ul) : "memory");
    return (unsigned long)shell_user_return;
}

_Noreturn void shell_run(void)
{
    char line[LINE_MAX];
    int mounted = fs_mount();
    KASSERT(mounted == FS_OK || mounted == FS_FORMATTED);
    uart_puts("[shell] CortexFS ready\n");

    for (;;) {
        uart_puts("cortex> ");
        if (read_line(line) != 0) {
            uart_puts("line too long\n");
            continue;
        }
        char *verb = line;
        while (*verb == ' ') {
            ++verb;
        }
        if (*verb == '\0') {
            continue;
        }
        char *arg = verb;
        while (*arg != '\0' && *arg != ' ') {
            ++arg;
        }
        if (*arg != '\0') {
            *arg++ = '\0';
        }
        while (*arg == ' ') {
            ++arg;
        }
        char *end = arg;
        while (*end != '\0' && *end != ' ') {
            ++end;
        }
        char *rest = end;
        while (*rest == ' ') {
            ++rest;
        }
        if (*rest != '\0') {
            uart_puts("expected one file name\n");
            continue;
        }
        *end = '\0';

        if (equal(verb, "help") && *arg == '\0') {
            uart_puts("help | ls | cat NAME | run NAME | quit\n");
        } else if (equal(verb, "ls") && *arg == '\0') {
            list_files();
        } else if (equal(verb, "cat") && *arg != '\0') {
            cat_file(arg);
        } else if (equal(verb, "run") && *arg != '\0') {
            run_file(arg);
        } else if (equal(verb, "quit") && *arg == '\0') {
            uart_puts("[shell] stopped\n");
            for (;;) {
                __asm__ volatile ("wfi");
            }
        } else {
            uart_puts("unknown command or bad arguments\n");
        }
    }
}
```

在 `source/kernel/trap_entry.S` 末尾追加。保存 Shell 调用者的寄存器后直接复用 `user_enter`，其记录下来的内核 SP 正是这个保存区。用户退出时，S 态陷阱返回路径将同一个 SP 带回 `shell_user_return`，最后以 `a0` 的退出值返回 C。

```asm
    .globl shell_enter
    .type shell_enter, @function
shell_enter:
    addi    sp, sp, -128
    sd      ra,   0(sp)
    sd      s0,   8(sp)
    sd      s1,  16(sp)
    sd      s2,  24(sp)
    sd      s3,  32(sp)
    sd      s4,  40(sp)
    sd      s5,  48(sp)
    sd      s6,  56(sp)
    sd      s7,  64(sp)
    sd      s8,  72(sp)
    sd      s9,  80(sp)
    sd      s10, 88(sp)
    sd      s11, 96(sp)
    sd      gp, 104(sp)
    sd      tp, 112(sp)
    li      a2, 0
    tail    user_enter
    .size shell_enter, . - shell_enter

    .globl shell_user_return
    .type shell_user_return, @function
shell_user_return:
    ld      ra,   0(sp)
    ld      s0,   8(sp)
    ld      s1,  16(sp)
    ld      s2,  24(sp)
    ld      s3,  32(sp)
    ld      s4,  40(sp)
    ld      s5,  48(sp)
    ld      s6,  56(sp)
    ld      s7,  64(sp)
    ld      s8,  72(sp)
    ld      s9,  80(sp)
    ld      s10, 88(sp)
    ld      s11, 96(sp)
    ld      gp, 104(sp)
    ld      tp, 112(sp)
    addi    sp, sp, 128
    ret
    .size shell_user_return, . - shell_user_return
```

在 `source/kernel/trap.c` 引入 `"shell.h"`，在原有 U 态 `ecall` 分支之前加入：

```c
    if (frame->from_user != 0 && shell_user_active()) {
        unsigned long resume_pc = shell_user_trap(frame, cause, pc);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }
```

此模式只开放应用程序所需的 `putchar` 和 `exit`，其他调用返回 `-ENOSYS`。应用异常如果已经委托到 S 态，则用状态 `0x80` 返回 Shell。启动前的三次 S 态定时器自检保持原样，Shell 模式不启动用户抢占定时器。

### 15.5　构建独立磁盘程序

**新增 `source/user/disk_app.S`**

```asm
#include "../abi/syscall.h"
    .section .text.app, "ax", @progbits
    .globl _disk_start
_disk_start:
    lla     t0, initial
    ld      t1, 0(t0)
    li      t2, 42
    bne     t1, t2, .Lbad
    lla     t0, zeroed
    ld      t1, 0(t0)
    bnez    t1, .Lbad
    sd      t2, 0(t0)

    lla     s0, message
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lok
    li      a7, ABI_SYS_PUTCHAR
    ecall
    addi    s0, s0, 1
    j       .Lprint
.Lok:
    li      a0, 7
    j       .Lexit
.Lbad:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

    .section .rodata.app, "a", @progbits
message:
    .asciz  "[disk-app] data and bss OK\n"

    .section .data.app, "aw", @progbits
    .balign 8
initial:
    .dword 42

    .section .bss.app, "aw", @nobits
    .balign 8
zeroed:
    .zero 8
```

**新增 `source/user/disk_app.ld`**

```ld
OUTPUT_ARCH(riscv)
ENTRY(_disk_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x20000000;
    .text : { *(.text.app) *(.rodata.app) } :text

    . = 0x20004000;
    .data : { *(.data.app) } :data
    .bss (NOLOAD) : { *(.bss.app) } :data
    /DISCARD/ : { *(.riscv.attributes) }

    ASSERT(SIZEOF(.text) <= 4096, "disk app code exceeds a page")
    ASSERT(ADDR(.bss) + SIZEOF(.bss) <= 0x20005000, "disk app data exceeds a page")
}
```

给 `source/kernel/main.c` 加入 `#include "shell.h"`。从 `virtio_blk_init();` 之后、原先的 `#if CORTEX_FS_DEMO` 之前插入：

```c
#if CORTEX_SHELL_DEMO
    smp_start();
    shell_run();
#else
```

在后面的 `user_run();` 之后、函数关闭大括号前插入 `#endif`。这样两条启动路径都复用 virtio-blk 和 SMP 初始化。

在 `source/Makefile` 添加 `SHELL_DEMO ?= 0`。给 `main.o` 和 `trap.o` 添上 `kernel/shell.h` 依赖，只给 `main.o` 的编译配方添上 `-DCORTEX_SHELL_DEMO=$(SHELL_DEMO)`。在内核 `OBJECTS` 末尾追加 `$(BUILD)/shell.o $(BUILD)/elf_load.o`，然后加入：

```makefile
.PHONY: shell-app
shell-app: $(BUILD)/shell-app.elf

$(BUILD)/disk_app.o: user/disk_app.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -c $< -o $@

$(BUILD)/shell-app.elf: $(BUILD)/disk_app.o user/disk_app.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/disk_app.ld $< -o $@

$(BUILD)/shell.o: kernel/shell.c kernel/shell.h kernel/elf_load.h kernel/panic.h \
                   kernel/trap.h abi/syscall.h drivers/uart.h fs/fs.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/elf_load.o: kernel/elf_load.c kernel/elf_load.h fs/fs.h \
                      mm/page.h mm/vm.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

把新规则放在既有构建规则后面，保留 `all` 为默认目标。`shell-app.elf` 只作为文件写入磁盘镜像，内核链接规则不依赖它。可以在不重编内核的情况下替换磁盘应用。

### 15.6　准备镜像并验收

**新增 `tests/ch15_shell.py`**

```python
"""Build a dedicated CortexFS image or run the Shell regression in QEMU."""

import argparse
import os
from pathlib import Path
import select
import subprocess
import tempfile
import time

from ch12_fs import DIRENT, FS_END, FS_FIRST, IMAGE_SIZE, INODE, OWNER, SECTOR, SUPER, offset


def image_bytes(app):
    payload = app.read_bytes()
    if not 0 < len(payload) <= 32 * 1024:
        raise ValueError("shell-app.elf must fit in one CortexFS file")

    image = bytearray(IMAGE_SIZE)
    SUPER.pack_into(image, offset(0), b"CORTEXFS", 1, SECTOR,
                    FS_END - FS_FIRST, 1, 2, 3, 16, 64)
    records = (
        (b"readme.txt", 0o644, b"file from CortexFS\n"),
        (b"hello.elf", 0o644, payload),
        (b"bad.elf", 0o644, b"not an ELF\n"),
        (b"private.txt", 0o600, b"owner-only text\n"),
    )
    for slot, (name, mode, data) in enumerate(records):
        block = 3 + slot * 64
        INODE.pack_into(image, offset(1) + slot * INODE.size,
                        len(data), OWNER, block, mode)
        DIRENT.pack_into(image, offset(2) + slot * DIRENT.size, slot + 1, name)
        image[offset(block):offset(block) + len(data)] = data
    return image


def read_until(proc, marker):
    result = bytearray()
    deadline = time.monotonic() + 10
    while marker not in result and time.monotonic() < deadline:
        ready, _, _ = select.select([proc.stdout], [], [], 0.1)
        if ready:
            chunk = os.read(proc.stdout.fileno(), 4096)
            if not chunk:
                break
            result.extend(chunk)
    text = result.decode(errors="replace").replace("\r\n", "\n")
    print(text, end="", flush=True)
    if marker not in result:
        raise RuntimeError(f"serial output did not contain {marker!r}")
    return text


def verify(qemu, kernel, image, expected):
    command = [
        qemu, "-machine", "virt", "-cpu", "rv64,sstc=true", "-bios", "none",
        "-kernel", str(kernel), "-m", "128M", "-smp", "3",
        "-display", "none", "-monitor", "none", "-serial", "stdio",
        "-global", "virtio-mmio.force-legacy=false",
        "-drive", f"if=none,id=disk,format=raw,cache=writethrough,file={image}",
        "-device", "virtio-blk-device,drive=disk",
    ]
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as proc:
        try:
            if "[shell] CortexFS ready" not in read_until(proc, b"cortex> "):
                raise RuntimeError("Shell mode did not start")
            steps = (
                (b"help", ("cat NAME | run NAME",)),
                (b"ls", ("\nreadme.txt\nhello.elf\nbad.elf\nprivate.txt\n",)),
                (b"cat readme.txt", ("\nfile from CortexFS\n",)),
                (b"cat private.txt", ("\npermission denied\n",)),
                (b"run private.txt", ("\npermission denied\n",)),
                (b"run bad.elf", ("\ninvalid ELF\n",)),
                (b"run missing.elf", ("\nfile not found\n",)),
                (b"run hello.elf", ("[shell] loaded from disk: hello.elf",
                                    "[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"run hello.elf", ("[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"quit", ("[shell] stopped",)),
            )
            for request, markers in steps:
                for byte in request + b"\r":
                    proc.stdin.write(bytes([byte]))
                    proc.stdin.flush()
                    time.sleep(0.003)
                end = b"[shell] stopped" if request == b"quit" else b"cortex> "
                reply = read_until(proc, end)
                if not all(marker in reply for marker in markers):
                    raise RuntimeError(f"unexpected response to {request!r}")
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()
    if image.read_bytes() != expected:
        raise RuntimeError("read-only Shell commands changed the image")
    print("\n[host] ch15 Shell and disk ELF regression passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--image", type=Path, help="create an interactive image without overwriting")
    mode.add_argument("--kernel", type=Path, help="run the regression on a temporary image")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    payload = image_bytes(args.app)
    if args.image:
        with args.image.open("xb") as image:
            image.write(payload)
    else:
        with tempfile.TemporaryDirectory(prefix="cortex-ch15-") as folder:
            image = Path(folder) / "disk.img"
            image.write_bytes(payload)
            verify(args.qemu, args.kernel.resolve(), image, payload)


if __name__ == "__main__":
    main()
```

<a id="verify-ch15"></a>

用独立构建目录先生成应用，再创建专用镜像。`--image` 会拒绝覆盖已经存在的文件。已有同名镜像时，复用它或改用另一个镜像名。

```bash
make -C source BUILD=../build/ch15 shell-app
python3 -B tests/ch15_shell.py build/ch15/shell-app.elf --image build/ch15/disk.img
make -C source BUILD=../build/ch15 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 all
riscv64-linux-gnu-readelf -h -lW build/ch15/shell-app.elf \
  > evidence/ch15/app-elf.log
```

手动运行时，把同样的 Make 参数用在 `qemu` 目标。见到 `cortex> ` 后，可以逐条输入下列命令。程序退出后应出现新的提示符。`quit` 结束 Shell，之后按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch15 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu
```

```text
ls
cat readme.txt
cat private.txt
run bad.elf
run hello.elf
run hello.elf
quit
```

运行自动化回归并保存串口记录。先开启 Bash 的 `pipefail`，Python 测试失败时整条管道也会返回失败。

```bash
set -o pipefail
python3 -B tests/ch15_shell.py build/ch15/shell-app.elf \
  --kernel build/ch15/kernel.elf 2>&1 | tee evidence/ch15/shell-regression.log
```

| 验收项       | 通过标准                                                                                       |
| ------------ | ---------------------------------------------------------------------------------------------- |
| 串口交互     | 命令回显、提示符、目录枚举和文本读取均正常                                                     |
| 文件约束     | 私有文件读取和加载均拒绝，缺失文件及无效 ELF 有错误反馈                                        |
| 磁盘加载     | `readelf` 显示 RX 和 RW 两个 LOAD 段。连续两次运行都打印数据与 BSS 校验通过，并返回 `0x07` |
| 退出与持久性 | 两次应用退出都回到 Shell，`quit` 可结束交互，宿主确认整张磁盘镜像字节未改动                  |

本章示例已在 QEMU 10.2.1 验证。应用从 CortexFS 连续加载两次，均通过已初始化数据和 BSS 检查并返回 `0x07`。拒绝了私有文件、无效 ELF 和缺失文件。磁盘镜像前后逐字节相同，第十四章的原有文件调用回归也通过。

### 15.7　只替换应用，不重新链接内核

在实验副本中，先保存内核 ELF 的哈希。编辑 `source/user/disk_app.S`，在原消息串追加 `[disk-app] built in chapter 15\n`，保留 `data and bss OK`。仅重建 `shell-app`，再核对哈希，用一张**新镜像**装入更新后的应用。

```bash
sha256sum build/ch15/kernel.elf > build/ch15/kernel-before.sha256
# 编辑 source/user/disk_app.S 后再运行下面的命令。
make -C source BUILD=../build/ch15 shell-app &&
  sha256sum -c build/ch15/kernel-before.sha256 &&
  python3 -B tests/ch15_shell.py build/ch15/shell-app.elf --image "$PWD/build/ch15/changed.img" &&
  make -C source BUILD=../build/ch15 DISK="$PWD/build/ch15/changed.img" \
    SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu
```

在 `cortex>` 再执行 `run hello.elf`，要求出现新消息、校验成功并退出 `0x07`。若仍看到旧消息，检查 `DISK` 是否指向新镜像；若出现 `invalid ELF`，先查段地址、长度和标志。`readelf -lW` 中 RW 段的 `MemSiz` 大于 `FileSiz`，差额包含不占用文件内容的 `.bss`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

