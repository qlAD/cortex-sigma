#include "kernel/elf_loader.h"
#include "fs/cortexfs.h"
#include "mm/page_allocator.h"
#include "mm/address_space.h"

enum { ELF_EXEC = 2, ELF_RISCV = 243, ELF_LOAD = 1 };
enum { ELF_X = 1, ELF_W = 2, ELF_R = 4 };

struct elf_header {
    unsigned char ident[16];
    uint16_t type, machine;
    uint32_t version;
    uint64_t entry, phoff, shoff;
    uint32_t flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

struct elf_segment {
    uint32_t type, flags;
    uint64_t offset, va, pa, filesz, memsz, align;
};

_Static_assert(sizeof(struct elf_header) == 64, "ELF64 header");
_Static_assert(sizeof(struct elf_segment) == 56, "ELF64 program header");

static int read_exact(const char *name, uint32_t uid, uint64_t offset,
                      void *dest, uint32_t len)
{
    int n = fs_read(name, uid, (uint32_t)offset, dest, len);
    return n < 0 ? n : (uint32_t)n == len ? FS_OK : ELF_INVALID;
}

static int valid_header(const struct elf_header *h, uint32_t size)
{
    return h->ident[0] == 0x7f && h->ident[1] == 'E' &&
           h->ident[2] == 'L' && h->ident[3] == 'F' &&
           h->ident[4] == 2 && h->ident[5] == 1 && h->ident[6] == 1 &&
           h->type == ELF_EXEC && h->machine == ELF_RISCV && h->version == 1 &&
           h->ehsize == sizeof(*h) && h->phentsize == sizeof(struct elf_segment) &&
           h->phnum == 2 && h->phoff >= sizeof(*h) &&
           h->phoff <= size && 2 * sizeof(struct elf_segment) <= size - h->phoff;
}

static int valid_segment(const struct elf_segment *p, uint32_t size)
{
    return p->type == ELF_LOAD && p->align == PAGE_SIZE &&
           (p->va & (PAGE_SIZE - 1)) == 0 &&
           (p->offset & (PAGE_SIZE - 1)) == 0 &&
           p->memsz > 0 && p->memsz <= PAGE_SIZE && p->filesz <= p->memsz &&
           p->offset <= size && p->filesz <= size - p->offset;
}

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image)
{
    struct fs_info info;
    int rc = fs_stat(name, &info);
    if (rc != FS_OK) {
        return rc;
    }
    rc = fs_check_access(name, uid, FS_ACCESS_READ);
    if (rc != FS_OK) {
        return rc;
    }

    struct elf_header h;
    rc = read_exact(name, uid, 0, &h, sizeof(h));
    if (rc != FS_OK) {
        return rc;
    }
    if (!valid_header(&h, info.size)) {
        return ELF_INVALID;
    }

    struct elf_segment segments[2];
    rc = read_exact(name, uid, h.phoff, segments, sizeof(segments));
    if (rc != FS_OK) {
        return rc;
    }
    const struct elf_segment *code = 0;
    const struct elf_segment *data = 0;
    for (unsigned int i = 0; i < 2; ++i) {
        const struct elf_segment *p = &segments[i];
        if (!valid_segment(p, info.size)) {
            return ELF_INVALID;
        }
        if (p->va == USER_TEXT_VA && p->flags == (ELF_R | ELF_X) && code == 0) {
            code = p;
        } else if (p->va == USER_SHARED_VA && p->flags == (ELF_R | ELF_W) &&
                   data == 0) {
            data = p;
        } else {
            return ELF_INVALID;
        }
    }
    if (code == 0 || data == 0 || (h.entry & 1) != 0 ||
        h.entry < code->va || h.entry - code->va >= code->filesz) {
        return ELF_INVALID;
    }

    void *pages[3] = {0, 0, 0};
    for (unsigned int i = 0; i < 3; ++i) {
        pages[i] = page_alloc();
        if (pages[i] == 0) {
            rc = ELF_NO_MEMORY;
            goto failed;
        }
    }
    rc = read_exact(name, uid, code->offset, pages[0], (uint32_t)code->filesz);
    if (rc != FS_OK) {
        goto failed;
    }
    if (data->filesz != 0) {
        rc = read_exact(name, uid, data->offset, pages[1], (uint32_t)data->filesz);
        if (rc != FS_OK) {
            goto failed;
        }
    }

    image->root = vm_space_create();
    vm_space_map_user(image->root, USER_TEXT_VA, pages[0], 1);
    vm_space_map_user(image->root, USER_SHARED_VA, pages[1], 0);
    vm_space_map_user(image->root, USER_STACK_A_VA, pages[2], 0);
    image->entry = h.entry;
    image->stack_top = USER_STACK_A_VA + PAGE_SIZE;
    __asm__ volatile ("fence.i" ::: "memory");
    return FS_OK;

failed:
    for (unsigned int i = 0; i < 3; ++i) {
        if (pages[i] != 0) {
            page_free(pages[i]);
        }
    }
    return rc;
}

void elf_release(struct loaded_elf *image)
{
    vm_activate(0);
    vm_space_unmap_stack(image->root, USER_STACK_A_VA);
    vm_space_destroy(image->root);
    image->root = 0;
}
