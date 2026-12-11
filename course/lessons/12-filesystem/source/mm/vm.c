#include "vm.h"
#include "page.h"
#include "../drivers/virtio_blk.h"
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
static unsigned long *kernel_root;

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
    for (unsigned int i = 0; i < VIRTIO_MMIO_SLOTS; ++i) {
        unsigned long pa = VIRTIO_MMIO_BASE + i * VIRTIO_MMIO_STRIDE;
        map_page(root, pa, pa, PTE_R | PTE_W);
    }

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
    kernel_root = root;

    volatile unsigned long *alias = (volatile unsigned long *)ALIAS_VA;
    *identity = 0x53563339ul;
    KASSERT(*alias == 0x53563339ul);
    *alias = 0x434f5254ul;
    KASSERT(*identity == 0x434f5254ul);
}

static void copy_table(unsigned long *dest, const unsigned long *source)
{
    for (unsigned int i = 0; i < 512; ++i) {
        dest[i] = source[i];
    }
}

unsigned long *vm_space_create(void)
{
    KASSERT(kernel_root != 0);
    KASSERT((kernel_root[0] & PTE_V) != 0);

    unsigned long *root = new_table();
    unsigned long *low = new_table();
    copy_table(root, kernel_root);
    copy_table(low, (const unsigned long *)pa_from_pte(kernel_root[0]));
    root[0] = pte_from_pa((unsigned long)low) | PTE_V;
    return root;
}

void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);
    KASSERT(va == USER_TEXT_VA || va == USER_SHARED_VA ||
            va == USER_STACK_A_VA || va == USER_STACK_B_VA);
    KASSERT((executable != 0) == (va == USER_TEXT_VA));
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(root, va, (unsigned long)pa, perm);
}

void vm_activate(unsigned long *root)
{
    if (root == 0) {
        root = kernel_root;
    }
    KASSERT(root != 0);

    unsigned long satp = SATP_SV39 | ((unsigned long)root >> 12);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(satp) : "memory");
    active_root = root;
}

void vm_space_unmap_stack(unsigned long *root, unsigned long va)
{
    KASSERT(root != 0 && root != kernel_root);
    KASSERT(va == USER_STACK_A_VA || va == USER_STACK_B_VA);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned long branch = low[(va >> 21) & 0x1ffu];
    KASSERT((branch & PTE_V) != 0);

    unsigned long *leaves = (unsigned long *)pa_from_pte(branch);
    unsigned long *leaf = &leaves[(va >> 12) & 0x1ffu];
    unsigned long entry = *leaf;
    KASSERT((entry & (PTE_V | PTE_U | PTE_W)) == (PTE_V | PTE_U | PTE_W));

    *leaf = 0;
    if (root == active_root) {
        __asm__ volatile ("sfence.vma %0, zero" :: "r"(va) : "memory");
    }
    page_free((void *)pa_from_pte(entry));
}

void vm_space_destroy(unsigned long *root)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned int slot = (USER_TEXT_VA >> 21) & 0x1ffu;
    KASSERT((low[slot] & PTE_V) != 0);
    unsigned long *leaves = (unsigned long *)pa_from_pte(low[slot]);
    unsigned int released = 0;

    for (unsigned int i = 0; i < 512; ++i) {
        if ((leaves[i] & PTE_V) != 0) {
            KASSERT((leaves[i] & PTE_U) != 0);
            page_free((void *)pa_from_pte(leaves[i]));
            ++released;
        }
    }

    KASSERT(released == 2);
    page_free(leaves);
    page_free(low);
    page_free(root);
}