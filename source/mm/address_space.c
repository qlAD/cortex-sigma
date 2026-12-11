#include "mm/address_space.h"
#include "mm/page_allocator.h"
#include "mm/pager.h"
#include "drivers/virtio_blk.h"
#include "kernel/panic.h"

#define UART0_PA 0x10000000ul
#define ALIAS_VA 0x40000000ul
#define SATP_SV39 (8ul << 60)


extern char __kernel_rw_start[];
static unsigned long *active_root;
static unsigned long *kernel_root;

unsigned long *vm_active_root(void)
{
    return active_root;
}

unsigned long *vm_kernel_root(void)
{
    return kernel_root;
}

unsigned long vm_pte_from_pa(unsigned long pa)
{
    return (pa >> 12) << 10;
}

unsigned long vm_pa_from_pte(unsigned long pte)
{
    return (pte >> 10) << 12;
}

static unsigned long *new_table(void)
{
    unsigned long *table = page_alloc();
    KASSERT(table != 0);
    return table;
}

unsigned long *vm_walk_leaf(unsigned long *table, unsigned long va, int create)
{
    for (int level = 2; level > 0; --level) {
        unsigned int index = (va >> (12 + 9 * level)) & 0x1ffu;
        unsigned long entry = table[index];

        if ((entry & VM_PTE_V) == 0) {
            if (!create) {
                return 0;
            }
            unsigned long *next = new_table();
            entry = vm_pte_from_pa((unsigned long)next) | VM_PTE_V;
            table[index] = entry;
        }
        KASSERT((entry & (VM_PTE_R | VM_PTE_W | VM_PTE_X)) == 0);
        table = (unsigned long *)vm_pa_from_pte(entry);
    }

    return &table[(va >> 12) & 0x1ffu];
}

void vm_fence_page(unsigned long va)
{
    __asm__ volatile ("sfence.vma %0, zero" :: "r"(va) : "memory");
}

static void map_page(unsigned long *table, unsigned long va,
                     unsigned long pa, unsigned long perm)
{
    KASSERT(((va | pa) & (PAGE_SIZE - 1)) == 0);
    unsigned long *leaf = vm_walk_leaf(table, va, 1);
    KASSERT((*leaf & VM_PTE_V) == 0);
    *leaf = vm_pte_from_pa(pa) | perm | VM_PTE_V | VM_PTE_A;
    if ((perm & VM_PTE_W) != 0) {
        *leaf |= VM_PTE_D;
    }
}

void vm_init(void)
{
    unsigned long *root = new_table();
    unsigned long rw_start = (unsigned long)__kernel_rw_start;

    for (unsigned long pa = RAM_BASE; pa < RAM_LIMIT; pa += PAGE_SIZE) {
        unsigned long perm = pa < rw_start ? VM_PTE_R | VM_PTE_X : VM_PTE_R | VM_PTE_W;
        map_page(root, pa, pa, perm);
    }
    map_page(root, UART0_PA, UART0_PA, VM_PTE_R | VM_PTE_W);
    for (unsigned int i = 0; i < VIRTIO_MMIO_SLOTS; ++i) {
        unsigned long pa = VIRTIO_MMIO_BASE + i * VIRTIO_MMIO_STRIDE;
        map_page(root, pa, pa, VM_PTE_R | VM_PTE_W);
    }

    volatile unsigned long *identity = page_alloc();
    KASSERT(identity != 0);
    map_page(root, ALIAS_VA, (unsigned long)identity, VM_PTE_R | VM_PTE_W);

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
    KASSERT((kernel_root[0] & VM_PTE_V) != 0);

    unsigned long *root = new_table();
    unsigned long *low = new_table();
    copy_table(root, kernel_root);
    copy_table(low, (const unsigned long *)vm_pa_from_pte(kernel_root[0]));
    root[0] = vm_pte_from_pa((unsigned long)low) | VM_PTE_V;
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

    unsigned long perm = VM_PTE_U | VM_PTE_R | (executable ? VM_PTE_X : VM_PTE_W);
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

    unsigned long *leaf = vm_walk_leaf(root, va, 0);
    KASSERT(leaf != 0);
    unsigned long entry = *leaf;
    KASSERT((entry & (VM_PTE_V | VM_PTE_U | VM_PTE_W)) == (VM_PTE_V | VM_PTE_U | VM_PTE_W));

    *leaf = 0;
    if (root == active_root) {
        vm_fence_page(va);
    }
    page_free((void *)vm_pa_from_pte(entry));
}

void vm_space_destroy(unsigned long *root)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);

    unsigned long *low = (unsigned long *)vm_pa_from_pte(root[0]);
    unsigned int slot = (USER_TEXT_VA >> 21) & 0x1ffu;
    KASSERT((low[slot] & VM_PTE_V) != 0);
    unsigned long *leaves = (unsigned long *)vm_pa_from_pte(low[slot]);
    unsigned int released = 0;

    for (unsigned int i = 0; i < 512; ++i) {
        if ((leaves[i] & VM_PTE_V) != 0) {
            KASSERT((leaves[i] & VM_PTE_U) != 0);
            page_free((void *)vm_pa_from_pte(leaves[i]));
            ++released;
        }
    }

    KASSERT(released == 2);
    page_free(leaves);
    page_free(low);
    page_free(root);
}


#define USER_VA_TOP (1ul << 38) /* Exclusive end of the lower canonical Sv39 half. */

static unsigned long page_chunk(unsigned long addr, unsigned long remaining)
{
    unsigned long left = PAGE_SIZE - (addr & (PAGE_SIZE - 1));
    return remaining < left ? remaining : left;
}

static int user_pte_ok(unsigned long entry, int write)
{
    unsigned long need = VM_PTE_V | VM_PTE_U | VM_PTE_R | (write ? VM_PTE_W : 0);
    unsigned long pa = vm_pa_from_pte(entry);
    return (entry & need) == need && pa >= RAM_BASE && pa < RAM_LIMIT;
}

int vm_user_range_ok(unsigned long *root, struct vm_pager *pager,
                     unsigned long addr, unsigned long len, int write)
{
    KASSERT(root != 0 && root == active_root && root != kernel_root);
    if (len == 0) {
        return 1;
    }
    if (addr >= USER_VA_TOP || len > USER_VA_TOP - addr) {
        return 0;
    }
    while (len != 0) {
        unsigned long *leaf = vm_walk_leaf(root, addr, 0);
        if (leaf == 0) {
            return 0;
        }
        if ((*leaf & VM_PTE_V) == 0) {
            /* The pager grants exactly this RW window, even when no PTE is present. */
            if (pager == 0 || addr < USER_ANON_VA || addr >= USER_ANON_END) {
                return 0;
            }
        } else if (!user_pte_ok(*leaf, write)) {
            return 0;
        }
        unsigned long bytes = page_chunk(addr, len);
        addr += bytes;
        len -= bytes;
    }
    return 1;
}

static unsigned char *user_chunk(unsigned long *root, struct vm_pager *pager,
                                 unsigned long addr, int write)
{
    if (addr >= USER_VA_TOP) {
        return 0;
    }
    unsigned long *leaf = vm_walk_leaf(root, addr, 0);
    if (leaf == 0 || ((*leaf & VM_PTE_V) == 0 &&
                      (pager == 0 || !vm_pager_fault(root, pager, addr)))) {
        return 0;
    }
    if (!user_pte_ok(*leaf, write)) {
        return 0;
    }
    /* Copy through the kernel alias while accounting for access to the user PTE. */
    unsigned long bits = VM_PTE_A | (write ? VM_PTE_D : 0);
    if ((*leaf & bits) != bits) {
        *leaf |= bits;
        vm_fence_page(addr & ~(PAGE_SIZE - 1));
    }
    return (unsigned char *)(vm_pa_from_pte(*leaf) + (addr & (PAGE_SIZE - 1)));
}

static int copy_user(unsigned long *root, struct vm_pager *pager, unsigned long addr,
                     unsigned char *dst, const unsigned char *src, unsigned long len)
{
    int write = src != 0;
    if (!vm_user_range_ok(root, pager, addr, len, write)) {
        return VM_COPY_FAULT;
    }
    for (unsigned long done = 0; done < len;) {
        unsigned long bytes = page_chunk(addr, len - done);
        unsigned char *user = user_chunk(root, pager, addr, write);
        if (user == 0) {
            return VM_COPY_FAULT;
        }
        for (unsigned long i = 0; i < bytes; ++i) {
            if (write) {
                user[i] = src[done + i];
            } else {
                dst[done + i] = user[i];
            }
        }
        /* A later swap-in may recycle this frame; don't keep its address. */
        done += bytes;
        addr += bytes;
    }
    return VM_COPY_OK;
}

int vm_copyin(unsigned long *root, struct vm_pager *pager, void *dst,
              unsigned long src, unsigned long len)
{
    KASSERT(dst != 0 || len == 0);
    return copy_user(root, pager, src, dst, 0, len);
}

int vm_copyout(unsigned long *root, struct vm_pager *pager, unsigned long dst,
               const void *src, unsigned long len)
{
    KASSERT(src != 0 || len == 0);
    return copy_user(root, pager, dst, 0, src, len);
}

int vm_copyinstr(unsigned long *root, struct vm_pager *pager, char *dst,
                 unsigned long src, unsigned long capacity)
{
    KASSERT(root != 0 && root == active_root && root != kernel_root && dst != 0);
    for (unsigned long done = 0; done < capacity;) {
        const unsigned char *user = user_chunk(root, pager, src, 0);
        if (user == 0) {
            return VM_COPY_FAULT;
        }
        unsigned long bytes = page_chunk(src, capacity - done);
        for (unsigned long i = 0; i < bytes; ++i) {
            char ch = (char)user[i];
            dst[done + i] = ch;
            if (ch == '\0') {
                return VM_COPY_OK;
            }
        }
        done += bytes;
        src += bytes;
    }
    return VM_COPY_TOO_LONG;
}
