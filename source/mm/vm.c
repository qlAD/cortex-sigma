#include "vm.h"
#include "page.h"
#include "../kernel/panic.h"

#define UART0_PA 0x10000000ul
#define ALIAS_VA 0x40000000ul
#define SATP_SV39 (8ul << 60)

enum {
    PTE_V = 1u << 0,
    PTE_R = 1u << 1,
    PTE_W = 1u << 2,
    PTE_X = 1u << 3,
    PTE_U = 1u << 4,
    PTE_A = 1u << 6,
    PTE_D = 1u << 7,
};

extern char __kernel_rw_start[];
static unsigned long *active_root;

static unsigned long pte_from_pa(unsigned long pa)
{
    return (pa >> 12) << 10;
}

static unsigned long pa_from_pte(unsigned long pte)
{
    return (pte >> 10) << 12;
}

static unsigned long *new_table(void)
{
    unsigned long *table = page_alloc();
    KASSERT(table != 0);
    return table;
}

static void map_page(unsigned long *table, unsigned long va,
                     unsigned long pa, unsigned long perm)
{
    KASSERT(((va | pa) & (PAGE_SIZE - 1)) == 0);

    for (int level = 2; level > 0; --level) {
        unsigned int index = (va >> (12 + 9 * level)) & 0x1ffu;
        unsigned long entry = table[index];

        if ((entry & PTE_V) == 0) {
            unsigned long *next = new_table();
            entry = pte_from_pa((unsigned long)next) | PTE_V;
            table[index] = entry;
        }
        KASSERT((entry & (PTE_R | PTE_W | PTE_X)) == 0);
        table = (unsigned long *)pa_from_pte(entry);
    }

    unsigned int index = (va >> 12) & 0x1ffu;
    KASSERT((table[index] & PTE_V) == 0);
    table[index] = pte_from_pa(pa) | perm | PTE_V | PTE_A;
    if ((perm & PTE_W) != 0) {
        table[index] |= PTE_D;
    }
}

void vm_init(void)
{
    unsigned long *root = new_table();
    unsigned long rw_start = (unsigned long)__kernel_rw_start;

    for (unsigned long pa = RAM_BASE; pa < RAM_LIMIT; pa += PAGE_SIZE) {
        unsigned long perm = pa < rw_start ? PTE_R | PTE_X : PTE_R | PTE_W;
        map_page(root, pa, pa, perm);
    }
    map_page(root, UART0_PA, UART0_PA, PTE_R | PTE_W);

    volatile unsigned long *identity = page_alloc();
    KASSERT(identity != 0);
    map_page(root, ALIAS_VA, (unsigned long)identity, PTE_R | PTE_W);

    unsigned long satp = SATP_SV39 | ((unsigned long)root >> 12);
    unsigned long actual;
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(satp) : "memory");
    __asm__ volatile ("csrr %0, satp" : "=r"(actual));
    KASSERT(actual == satp);

    active_root = root;

    volatile unsigned long *alias = (volatile unsigned long *)ALIAS_VA;
    *identity = 0x53563339ul;
    KASSERT(*alias == 0x53563339ul);
    *alias = 0x434f5254ul;
    KASSERT(*identity == 0x434f5254ul);
}

void vm_map_user_page(unsigned long va, void *pa, int executable)
{
    KASSERT(active_root != 0);
    KASSERT(va >= PAGE_SIZE && va < (1ul << 38));
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(active_root, va, (unsigned long)pa, perm);
    __asm__ volatile ("sfence.vma zero, zero" ::: "memory");
}