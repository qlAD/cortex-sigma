#include "selftest/selftest.h"
#include "kernel/panic.h"
#include "drivers/uart.h"
#include "fs/cortexfs.h"
#include "mm/page_allocator.h"

enum { OWNER = 1000, VISITOR = 1001, PRIVATE_SIZE = 1317 };
static const char private_name[] = "notes.bin";
static const char public_name[] = "public.txt";
static const char public_text[] = "Cortex-Sigma public file\n";

static uint8_t private_byte(unsigned int offset)
{
    return (uint8_t)(0x3c + 17 * offset + (offset >> 9));
}

void filesystem_test_run(void)
{
    int mount_result = fs_mount();
    KASSERT(mount_result != FS_ERR_CORRUPT && "unrecognized or corrupt CortexFS metadata");
    KASSERT(mount_result == FS_OK || mount_result == FS_FORMATTED);
    uart_puts(mount_result == FS_FORMATTED ? "[fs] formatted blank CortexFS v1\n" :
                                           "[fs] mounted existing CortexFS v1\n");

    uint8_t *buf = page_alloc();
    KASSERT(buf != 0);
    struct fs_info info;
    if (fs_stat(private_name, &info) == FS_ERR_NOT_FOUND) {
        KASSERT(fs_create(private_name, OWNER, 0600) == FS_OK);
        for (unsigned int i = 0; i < PRIVATE_SIZE; ++i) {
            buf[i] = private_byte(i);
        }
        KASSERT(fs_write(private_name, OWNER, buf, PRIVATE_SIZE) == FS_OK);
        uart_puts("[fs] created notes.bin (uid=1000 mode=0600)\n");
    }
    if (fs_stat(public_name, &info) == FS_ERR_NOT_FOUND) {
        KASSERT(fs_create(public_name, OWNER, 0644) == FS_OK);
        KASSERT(fs_write(public_name, OWNER, public_text, sizeof(public_text) - 1) == FS_OK);
        uart_puts("[fs] created public.txt (uid=1000 mode=0644)\n");
    }

    KASSERT(fs_stat(private_name, &info) == FS_OK);
    KASSERT(info.owner == OWNER && info.mode == 0600 && info.size == PRIVATE_SIZE);
    KASSERT(fs_stat(public_name, &info) == FS_OK);
    KASSERT(info.owner == OWNER && info.mode == 0644 && info.size == sizeof(public_text) - 1);
    uart_puts("[fs] both inode owners, modes and sizes verified\n");

    for (unsigned int i = 0; i < PRIVATE_SIZE + 1; ++i) {
        buf[i] = 0xee;
    }
    KASSERT(fs_read(private_name, VISITOR, 0, buf, 1) == FS_ERR_DENIED && buf[0] == 0xee);
    KASSERT(fs_read(private_name, 0, 0, buf, 1) == FS_ERR_DENIED);
    KASSERT(fs_write(private_name, VISITOR, "X", 1) == FS_ERR_DENIED);
    KASSERT(fs_write(public_name, VISITOR, "X", 1) == FS_ERR_DENIED);
    uart_puts("[fs] visitor denied private read and both writes\n");

    KASSERT(fs_read(private_name, OWNER, 0, buf, PRIVATE_SIZE + 1) == PRIVATE_SIZE);
    for (unsigned int i = 0; i < PRIVATE_SIZE; ++i) {
        KASSERT(buf[i] == private_byte(i));
    }
    KASSERT(buf[PRIVATE_SIZE] == 0xee);
    KASSERT(fs_read(public_name, VISITOR, 0, buf, sizeof(public_text)) == sizeof(public_text) - 1);
    for (unsigned int i = 0; i < sizeof(public_text) - 1; ++i) {
        KASSERT(buf[i] == (uint8_t)public_text[i]);
    }
    uart_puts("[fs] owner read private payload; visitor read public text\n");

    KASSERT(fs_read(private_name, OWNER, 509, buf, 11) == 11);
    for (unsigned int i = 0; i < 11; ++i) {
        KASSERT(buf[i] == private_byte(509 + i));
    }
    KASSERT(fs_read(private_name, OWNER, PRIVATE_SIZE, buf, 1) == 0);
    KASSERT(fs_stat("missing.txt", &info) == FS_ERR_NOT_FOUND);
    KASSERT(fs_create(private_name, OWNER, 0600) == FS_ERR_EXISTS);
    KASSERT(fs_create("../bad", OWNER, 0600) == FS_ERR_INVALID);
    KASSERT(fs_write(private_name, OWNER, buf, FS_FILE_MAX + 1) == FS_ERR_INVALID);
    uart_puts("[fs] EOF, cross-block read and invalid requests passed\n");
    page_free(buf);
}
