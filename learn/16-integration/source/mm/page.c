#include "page.h"
#include "../kernel/panic.h"

#define RAM_PAGE_COUNT ((RAM_LIMIT - RAM_BASE) / PAGE_SIZE)

struct free_page {
    struct free_page *next;
};

extern char __kernel_end[];

static unsigned long first_page;
static unsigned long next_page;
static struct free_page *free_pages;
static unsigned char allocated[RAM_PAGE_COUNT];

static unsigned long page_index(unsigned long address)
{
    return (address - RAM_BASE) / PAGE_SIZE;
}

void page_init(void)
{
    KASSERT(first_page == 0);
    first_page = (unsigned long)__kernel_end;
    KASSERT(first_page >= RAM_BASE && first_page < RAM_LIMIT);
    KASSERT((first_page & (PAGE_SIZE - 1)) == 0);
    next_page = first_page;
}

void *page_alloc(void)
{
    unsigned long address;

    KASSERT(first_page != 0);
    if (free_pages != 0) {
        address = (unsigned long)free_pages;
        free_pages = free_pages->next;
    } else {
        if (next_page == RAM_LIMIT) {
            return 0;
        }
        address = next_page;
        next_page += PAGE_SIZE;
    }

    allocated[page_index(address)] = 1;
    unsigned long *words = (unsigned long *)address;

    for (unsigned long i = 0; i < PAGE_SIZE / sizeof(*words); ++i) {
        words[i] = 0;
    }
    return words;
}

void page_free(void *page)
{
    unsigned long address = (unsigned long)page;

    KASSERT(address >= first_page && address < next_page);
    KASSERT((address & (PAGE_SIZE - 1)) == 0);
    KASSERT(allocated[page_index(address)] != 0);

    allocated[page_index(address)] = 0;
    struct free_page *entry = page;
    entry->next = free_pages;
    free_pages = entry;
}

unsigned long page_allocated_count(void)
{
    unsigned long count = 0;
    for (unsigned long i = 0; i < RAM_PAGE_COUNT; ++i) {
        count += allocated[i] != 0;
    }
    return count;
}

void page_self_test(void)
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