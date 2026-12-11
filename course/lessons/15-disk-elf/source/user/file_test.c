#include "../abi/syscall.h"
#include "../abi/user_layout.h"

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

enum { SAMPLE_SIZE = 32 };
static const char notes[] = "notes.bin";
static const char public_name[] = "public.txt";
static const char public_text[] = "Cortex-Sigma public file\n";
static const char roundtrip[] = "roundtrip.bin";

static long syscall3(unsigned long number, unsigned long x, unsigned long y, unsigned long z)
{
    register unsigned long a0 __asm__("a0") = x;
    register unsigned long a1 __asm__("a1") = y;
    register unsigned long a2 __asm__("a2") = z;
    register unsigned long a7 __asm__("a7") = number;
    __asm__ volatile ("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
    return (long)a0;
}

static long file_open(const char *name, unsigned long mode)
{
    return syscall3(ABI_SYS_OPEN, (unsigned long)name, mode, 0);
}

static long file_read(unsigned long fd, void *dest, unsigned long len)
{
    return syscall3(ABI_SYS_READ, fd, (unsigned long)dest, len);
}

static long file_write(unsigned long fd, const void *src, unsigned long len)
{
    return syscall3(ABI_SYS_WRITE, fd, (unsigned long)src, len);
}

static long file_close(unsigned long fd)
{
    return syscall3(ABI_SYS_CLOSE, fd, 0, 0);
}

static unsigned char private_byte(unsigned int i)
{
    return (unsigned char)(0x3c + 17 * i);
}

static int owner_test(void)
{
    unsigned char local[SAMPLE_SIZE];
    unsigned char *edge = (unsigned char *)(USER_SHARED_VA + USER_PAGE_BYTES - 4);
    char no_nul[ABI_FILE_NAME_MAX + 1];
    for (unsigned int i = 0; i < sizeof(no_nul); ++i) {
        no_nul[i] = 'z';
    }
    CHECK(file_open(no_nul, ABI_O_READ) == -ABI_ENAMETOOLONG);
    CHECK(file_open((const char *)0x81000000ul, ABI_O_READ) == -ABI_EFAULT);
    CHECK(file_open("missing.txt", ABI_O_READ) == -ABI_ENOENT);
    CHECK(file_open(notes, (1ul << 32) | ABI_O_READ) == -ABI_EINVAL);
    CHECK(syscall3(127, 0, 0, 0) == -ABI_ENOSYS);

    long fd = file_open(notes, ABI_O_READ);
    CHECK(fd == ABI_FILE_FIRST_FD);
    CHECK(file_read(fd, local, 1ul << 32) == -ABI_EINVAL);
    CHECK(file_read((1ul << 32) | fd, local, 1) == -ABI_EBADF);
    CHECK(file_write(fd, local, 1) == -ABI_EBADF);
    CHECK(file_read(fd, (void *)USER_TEXT_VA, 1) == -ABI_EFAULT);
    CHECK(file_read(fd, (void *)0x81000000ul, 1) == -ABI_EFAULT);
    CHECK(file_read(fd, (void *)((1ul << 39) | USER_SHARED_VA), 1) == -ABI_EFAULT);
    CHECK(file_read(fd, (void *)-2ul, 8) == -ABI_EFAULT);

    for (unsigned int i = 0; i < 4; ++i) {
        edge[i] = 0xa5;
    }
    CHECK(file_read(fd, edge, 8) == -ABI_EFAULT);
    for (unsigned int i = 0; i < 4; ++i) {
        CHECK(edge[i] == 0xa5);
    }
    /* The NUL is at the last accessible byte; the next page need not exist. */
    edge[3] = '\0';
    edge[0] = 'n';
    edge[1] = 'o';
    edge[2] = 'p';
    CHECK(file_open((const char *)edge, ABI_O_READ) == -ABI_ENOENT);
    edge[3] = 'e';
    CHECK(file_open((const char *)edge, ABI_O_READ) == -ABI_EFAULT);
    CHECK(file_read(fd, 0, 0) == 0);

    unsigned char *data = local;
    const char *output_name = roundtrip;
#if CORTEX_PAGING_DEMO
    data = (unsigned char *)(USER_ANON_VA + USER_PAGE_BYTES - 8);
#endif
    /* Bad reads above must not have consumed any bytes of the file. */
    CHECK(file_read(fd, data, SAMPLE_SIZE) == SAMPLE_SIZE);
    for (unsigned int i = 0; i < SAMPLE_SIZE; ++i) {
        CHECK(data[i] == private_byte(i));
    }
    CHECK(file_close(fd) == 0);

#if CORTEX_PAGING_DEMO
    char *split_name = (char *)(USER_ANON_VA + 4 * USER_PAGE_BYTES - 5);
    for (unsigned int i = 0; i < sizeof(roundtrip); ++i) {
        split_name[i] = roundtrip[i];
    }
    output_name = split_name;
#endif
    fd = file_open(output_name, ABI_O_READ | ABI_O_WRITE);
    CHECK(fd == ABI_FILE_FIRST_FD);
    long present = file_read(fd, local, SAMPLE_SIZE);
    if (present == 0) {
        CHECK(file_write(fd, data, SAMPLE_SIZE) == SAMPLE_SIZE);
    }
    CHECK(file_write(fd, (const void *)0x81000000ul, 1) == -ABI_EFAULT);
    CHECK(file_write(fd, edge, 8) == -ABI_EFAULT);
    if (present == 0) {
        present = file_read(fd, local, SAMPLE_SIZE);
    }
    CHECK(present == SAMPLE_SIZE);
    for (unsigned int i = 0; i < SAMPLE_SIZE; ++i) {
        CHECK(local[i] == private_byte(i));
    }
    CHECK(file_read(fd, local, 1) == 0);
    CHECK(file_close(fd) == 0);
    CHECK(file_read(fd, local, 1) == -ABI_EBADF);
    return 0;
}

static int visitor_test(void)
{
    /* a2 cannot impersonate UID 1000: open has only two arguments. */
    CHECK(syscall3(ABI_SYS_OPEN, (unsigned long)notes, ABI_O_READ, 1000) == -ABI_EACCES);
    CHECK(file_open(roundtrip, ABI_O_WRITE) == -ABI_EACCES);
    CHECK(file_open(public_name, ABI_O_WRITE) == -ABI_EACCES);
    CHECK(file_open(public_name, ABI_O_READ | ABI_O_WRITE) == -ABI_EACCES);

    char buf[sizeof(public_text)];
    CHECK(file_read(ABI_FILE_FIRST_FD, buf, 1) == -ABI_EBADF);
    long a = file_open(public_name, ABI_O_READ);
    long b = file_open(public_name, ABI_O_READ);
    CHECK(a == ABI_FILE_FIRST_FD && b == a + 1);
    CHECK(file_read(a, buf, 3) == 3);
    CHECK(file_read(b, buf, sizeof(buf)) == sizeof(public_text) - 1);
    for (unsigned int i = 0; i < sizeof(public_text) - 1; ++i) {
        CHECK(buf[i] == public_text[i]);
    }
    CHECK(file_read(a, buf, sizeof(buf)) == sizeof(public_text) - 4);
    CHECK(buf[0] == public_text[3]);
    CHECK(file_write(a, "X", 1) == -ABI_EBADF);
    CHECK(file_close(a) == 0 && file_close(b) == 0);

    for (unsigned int slot = 0; slot < ABI_FILE_FDS; ++slot) {
        CHECK(file_open(public_name, ABI_O_READ) == ABI_FILE_FIRST_FD + slot);
    }
    CHECK(file_open(public_name, ABI_O_READ) == -ABI_EMFILE);
    for (unsigned int slot = 0; slot < ABI_FILE_FDS; ++slot) {
        CHECK(file_close(ABI_FILE_FIRST_FD + slot) == 0);
    }
    CHECK(file_close(ABI_FILE_FIRST_FD) == -ABI_EBADF);
    return 0;
}

int user_file_test(unsigned long visitor)
{
    return visitor ? visitor_test() : owner_test();
}
