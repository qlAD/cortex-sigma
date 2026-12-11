#include "selftest/selftest.h"
#include "kernel/panic.h"
#include "mm/page_allocator.h"

void page_test_run(void)
{
    unsigned long *first = page_alloc();
    unsigned long *second = page_alloc();

    KASSERT(first != 0 && second != 0 && first != second);
    first[0] = 0x55aaul;
    first[PAGE_SIZE / sizeof(*first) - 1] = 0xaa55ul;
    page_free(first);

    unsigned long *reused = page_alloc();
    KASSERT(reused == first);
    for (unsigned long i = 0; i < PAGE_SIZE / sizeof(*reused); ++i) {
        KASSERT(reused[i] == 0);
    }

    page_free(reused);
    page_free(second);
}
