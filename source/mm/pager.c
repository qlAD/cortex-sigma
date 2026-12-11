#include "mm/pager.h"
#include "mm/address_space.h"
#include "mm/page_allocator.h"
#include "mm/swap.h"
#include "kernel/panic.h"

#define ANON_PERM (VM_PTE_U | VM_PTE_R | VM_PTE_W | VM_PTE_D)

_Static_assert(USER_PAGE_BYTES == PAGE_SIZE, "user page size");
_Static_assert((USER_ANON_VA & (PAGE_SIZE - 1)) == 0, "aligned anonymous window");
_Static_assert(USER_ANON_VA >= USER_STACK_B_VA + PAGE_SIZE &&
               ((USER_ANON_END - 1) >> 21) == (USER_TEXT_VA >> 21),
               "anonymous pages use the pinned mappings' existing leaf table");
_Static_assert(VM_ANON_RESIDENT_LIMIT > 0 && VM_ANON_RESIDENT_LIMIT < USER_ANON_PAGES,
               "the demo must outgrow its resident budget");

static unsigned long anon_va(unsigned int index)
{
    return USER_ANON_VA + index * PAGE_SIZE;
}

static unsigned long *anon_leaf(unsigned long *root, unsigned int index)
{
    unsigned long *leaf = vm_walk_leaf(root, anon_va(index), 0);
    KASSERT(leaf != 0);
    return leaf;
}

static void evict_anon(unsigned long *root, struct vm_pager *pager)
{
    /* Only hart 0 uses this root, and traps run with SIE cleared. */
    for (unsigned int scanned = 0; scanned < 2 * USER_ANON_PAGES; ++scanned) {
        unsigned int index = pager->hand;
        pager->hand = (index + 1) % USER_ANON_PAGES;
        unsigned long *pte = anon_leaf(root, index);
        if ((*pte & VM_PTE_V) == 0) {
            continue;
        }

        KASSERT(pager->backing[index] == 0);
        if ((*pte & VM_PTE_A) != 0) {
            *pte &= ~VM_PTE_A;
            vm_fence_page(anon_va(index));
            ++pager->second_chances;
            continue;
        }

        int slot = swap_slot_alloc();
        KASSERT(slot >= 0 && "swap slots exhausted");
        void *frame = (void *)vm_pa_from_pte(*pte);
        if (swap_write((unsigned int)slot, frame) != 0) {
            swap_slot_free((unsigned int)slot);
            panic_at(__FILE__, __LINE__, "swap-out I/O failed");
        }

        pager->backing[index] = (unsigned int)slot + 1;
        *pte = 0;
        vm_fence_page(anon_va(index));
        page_free(frame);
        --pager->resident;
        ++pager->swap_outs;
        return;
    }
    panic_at(__FILE__, __LINE__, "clock found no resident victim");
}

int vm_pager_fault(unsigned long *root, struct vm_pager *pager, unsigned long addr)
{
    if (addr < USER_ANON_VA || addr >= USER_ANON_END) {
        return 0;
    }
    KASSERT(root != 0 && root == vm_active_root() && root != vm_kernel_root());
    KASSERT(pager->resident <= VM_ANON_RESIDENT_LIMIT);
    unsigned int index = (addr - USER_ANON_VA) / PAGE_SIZE;
    unsigned long va = anon_va(index);
    unsigned long *pte = anon_leaf(root, index);
    unsigned int backing = pager->backing[index];

    if ((*pte & VM_PTE_V) != 0) {
        /* If the hart faults on A=0 instead of setting it, record the hit here. */
        const unsigned long mask = VM_PTE_V | VM_PTE_U | VM_PTE_R | VM_PTE_W | VM_PTE_X | VM_PTE_A | VM_PTE_D;
        if ((*pte & mask) != (VM_PTE_V | ANON_PERM)) {
            return 0;
        }
        KASSERT(backing == 0);
        *pte |= VM_PTE_A;
        vm_fence_page(va);
        ++pager->access_faults;
        return 1;
    }

    if (pager->resident == VM_ANON_RESIDENT_LIMIT) {
        evict_anon(root, pager);
    }
    void *frame = page_alloc();
    KASSERT(frame != 0);
    if (backing != 0 && swap_read(backing - 1, frame) != 0) {
        page_free(frame);
        panic_at(__FILE__, __LINE__, "swap-in I/O failed");
    }

    *pte = vm_pte_from_pa((unsigned long)frame) | ANON_PERM | VM_PTE_V | VM_PTE_A;
    vm_fence_page(va);
    ++pager->resident;
    if (pager->resident > pager->peak) {
        pager->peak = pager->resident;
    }
    if (backing == 0) {
        ++pager->zero_faults;
    } else {
        swap_slot_free(backing - 1);
        pager->backing[index] = 0;
        ++pager->swap_ins;
    }
    return 1;
}

void vm_pager_destroy(unsigned long *root, struct vm_pager *pager)
{
    KASSERT(root != 0 && root != vm_kernel_root() && root != vm_active_root());
    for (unsigned int i = 0; i < USER_ANON_PAGES; ++i) {
        unsigned long *pte = anon_leaf(root, i);
        unsigned long entry = *pte;
        unsigned int backing = pager->backing[i];
        if ((entry & VM_PTE_V) != 0) {
            KASSERT(backing == 0 && pager->resident != 0);
            *pte = 0;
            page_free((void *)vm_pa_from_pte(entry));
            --pager->resident;
        } else if (backing != 0) {
            swap_slot_free(backing - 1);
            pager->backing[i] = 0;
        }
    }
    KASSERT(pager->resident == 0);
}
