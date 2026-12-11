#include "kernel/shell.h"
#include "kernel/elf_loader.h"
#include "kernel/panic.h"
#include "trap.h"
#include "abi/syscall.h"
#include "drivers/uart.h"
#include "fs/cortexfs.h"
#include "mm/address_space.h"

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
