#include "kernel/file_syscall.h"
#include "fs/cortexfs.h"
#include "mm/address_space.h"

_Static_assert(ABI_FILE_NAME_MAX == FS_NAME_MAX, "file name ABI matches CortexFS");
_Static_assert(ABI_FILE_IO_MAX <= FS_FILE_MAX, "syscall I/O fits CortexFS");

/* One syscall caller on hart 0, with preemption disabled during the trap. */
static unsigned char io_buf[ABI_FILE_IO_MAX];

static long file_error(int status)
{
    switch (status) {
    case FS_ERR_NOT_FOUND: return -ABI_ENOENT;
    case FS_ERR_DENIED:    return -ABI_EACCES;
    case FS_ERR_INVALID:   return -ABI_EINVAL;
    default:               return -ABI_EIO;
    }
}

static struct file_handle *lookup_fd(struct file_table *table, unsigned long fd)
{
    if (fd < ABI_FILE_FIRST_FD || fd - ABI_FILE_FIRST_FD >= ABI_FILE_FDS) {
        return 0;
    }
    struct file_handle *handle = &table->handles[fd - ABI_FILE_FIRST_FD];
    return handle->flags != 0 ? handle : 0;
}

static long file_open(struct file_table *table, unsigned long *root, struct vm_pager *pager,
                      unsigned long user_name, unsigned long flags)
{
    if (flags == 0 || (flags & ~(unsigned long)(ABI_O_READ | ABI_O_WRITE)) != 0) {
        return -ABI_EINVAL;
    }
    char name[ABI_FILE_NAME_MAX + 1];
    int rc = vm_copyinstr(root, pager, name, user_name, sizeof(name));
    if (rc != VM_COPY_OK) {
        return rc == VM_COPY_TOO_LONG ? -ABI_ENAMETOOLONG : -ABI_EFAULT;
    }

    unsigned int access = (flags & ABI_O_READ ? FS_ACCESS_READ : 0) |
                          (flags & ABI_O_WRITE ? FS_ACCESS_WRITE : 0);
    rc = fs_check_access(name, table->uid, access);
    if (rc != FS_OK) {
        return file_error(rc);
    }
    for (unsigned int slot = 0; slot < ABI_FILE_FDS; ++slot) {
        struct file_handle *handle = &table->handles[slot];
        if (handle->flags == 0) {
            for (unsigned int i = 0; i < sizeof(handle->name); ++i) {
                handle->name[i] = name[i];
                if (name[i] == '\0') {
                    break;
                }
            }
            handle->offset = 0;
            handle->flags = (unsigned int)flags;
            return ABI_FILE_FIRST_FD + slot;
        }
    }
    return -ABI_EMFILE;
}

static long file_read(struct file_table *table, unsigned long *root, struct vm_pager *pager,
                      unsigned long fd, unsigned long dst, unsigned long len)
{
    struct file_handle *handle = lookup_fd(table, fd);
    if (handle == 0 || (handle->flags & ABI_O_READ) == 0) {
        return -ABI_EBADF;
    }
    if (len > ABI_FILE_IO_MAX) {
        return -ABI_EINVAL;
    }
    if (!vm_user_range_ok(root, pager, dst, len, 1)) {
        return -ABI_EFAULT;
    }
    int count = fs_read(handle->name, table->uid, handle->offset, io_buf, (uint32_t)len);
    if (count < 0) {
        return file_error(count);
    }
    if (vm_copyout(root, pager, dst, io_buf, (unsigned long)count) != VM_COPY_OK) {
        return -ABI_EFAULT;
    }
    handle->offset += (uint32_t)count;
    return count;
}

static long file_write(struct file_table *table, unsigned long *root, struct vm_pager *pager,
                       unsigned long fd, unsigned long src, unsigned long len)
{
    struct file_handle *handle = lookup_fd(table, fd);
    if (handle == 0 || (handle->flags & ABI_O_WRITE) == 0) {
        return -ABI_EBADF;
    }
    if (len > ABI_FILE_IO_MAX) {
        return -ABI_EINVAL;
    }
    if (vm_copyin(root, pager, io_buf, src, len) != VM_COPY_OK) {
        return -ABI_EFAULT;
    }
    int rc = fs_write(handle->name, table->uid, io_buf, (uint32_t)len);
    if (rc != FS_OK) {
        return file_error(rc);
    }
    handle->offset = 0;
    return (long)len;
}

long file_syscall(struct file_table *table, unsigned long *root, struct vm_pager *pager,
                  unsigned long number, const unsigned long args[3])
{
    switch (number) {
    case ABI_SYS_OPEN:
        return file_open(table, root, pager, args[0], args[1]);
    case ABI_SYS_READ:
        return file_read(table, root, pager, args[0], args[1], args[2]);
    case ABI_SYS_WRITE:
        return file_write(table, root, pager, args[0], args[1], args[2]);
    case ABI_SYS_CLOSE: {
        struct file_handle *handle = lookup_fd(table, args[0]);
        if (handle == 0) {
            return -ABI_EBADF;
        }
        handle->flags = 0;
        return 0;
    }
    default:
        return -ABI_ENOSYS;
    }
}

void file_close_all(struct file_table *table)
{
    for (unsigned int i = 0; i < ABI_FILE_FDS; ++i) {
        table->handles[i].flags = 0;
    }
}
