#ifndef CORTEX_ABI_SYSCALL_H
#define CORTEX_ABI_SYSCALL_H

#define ABI_SYS_PUTCHAR 1
#define ABI_SYS_EXIT 2
#define ABI_SYS_YIELD 3
#define ABI_ENOSYS 38

#define ABI_SYS_MUTEX_LOCK 4
#define ABI_SYS_MUTEX_UNLOCK 5
#define ABI_EPERM 1
#define ABI_EDEADLK 35

/* File ABI. The original calls 1–5 keep their numbers and semantics. */
#define ABI_SYS_OPEN  6
#define ABI_SYS_READ  7
#define ABI_SYS_WRITE 8
#define ABI_SYS_CLOSE 9

#define ABI_O_READ  1
#define ABI_O_WRITE 2
#define ABI_FILE_FIRST_FD 3
#define ABI_FILE_FDS      4
#define ABI_FILE_NAME_MAX 27
#define ABI_FILE_IO_MAX   4096

#define ABI_ENOENT       2
#define ABI_EIO          5
#define ABI_EBADF        9
#define ABI_EACCES       13
#define ABI_EFAULT       14
#define ABI_EINVAL       22
#define ABI_EMFILE       24
#define ABI_ENAMETOOLONG 36

#endif