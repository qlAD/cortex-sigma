# 05 · Physical pages and Sv39

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`b4b6292`](https://github.com/qlAD/cortex-sigma/tree/b4b6292a34843ebd86d27842da2ea54d068aabad). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-05-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" b4b6292a34843ebd86d27842da2ea54d068aabad && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 04’s result (reference `2fa5476`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: can two different addresses refer to the same bytes?

A physical page is storage; a virtual address is a name looked up with a page table. Predict whether writing through a virtual alias will change a read through the identity mapping of the same page.

## Implement it

1. In `source/mm/page.c`, build a free list of aligned 4 KiB pages past the linked kernel region. On allocation, remove a free page and zero it. Exercise reuse: write a word, return the page, reallocate, and check zeroing.
2. In `source/mm/vm.c`, use VPN indices of 9 bits per level in a three-level tree. A valid intermediate PTE has no R/W/X; allocate another zeroed table when it's missing. A leaf encodes `PA >> 12` in the PPN and sets V and the required R/W/X and A/D bits. Do not map address zero.
3. Map code and read-only data separately from writable kernel data, identity-map RAM and the UART for code that already uses physical addresses, and add a writable alias at `0x40000000` to an allocated page. Enable mode 8 (Sv39) via `satp`, then execute `sfence.vma`. Write through the alias and verify via the identity mapping, then reverse the direction.
4. Add a separate `VM_FAULT_TEST=1` configuration to read zero on purpose after virtual memory is live. Keep this negative image out of subsequent normal builds.

```bash
make -C source BUILD="$run/sv39" VM_FAULT_TEST=0 qemu
make -C source BUILD="$run/null-fault" VM_FAULT_TEST=1 qemu
```

## What proves it?

The normal run reports `page reuse and zeroing passed` and `Sv39 enabled; alias read/write passed`. The fault variant reaches the zero probe and reports `scause=0xd` (load page fault) and `stval=0`, then stops in the expected panic. Exit each QEMU with **Ctrl+A, then x**. **Exercise:** change the test value written via the alias and the matching `KASSERT` (the `0x434f5254` pair); leave the page mapping intact and verify both names still observe the new value. If UART goes silent immediately after writing `satp`, check that the executing instructions, current stack and UART still have valid translations; a readable RAM mapping is not enough to execute code through it.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 05 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch05>) · [Previous 04](../04-traps/README.md) · [Next 06](../06-user-mode/README.md)
