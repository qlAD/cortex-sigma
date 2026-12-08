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