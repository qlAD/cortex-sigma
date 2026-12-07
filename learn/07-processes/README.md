# 07 · Processes and isolated address spaces

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`3798361`](https://github.com/qlAD/cortex-sigma/tree/3798361e35ba18c84c39865c6739a74f2805ec32). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-07-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 3798361e35ba18c84c39865c6739a74f2805ec32 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 06’s result (reference `ea5891c`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: if A and B both say `0x20002000`, are they using the same stack?

A process ties a saved execution context to an address space. Two roots can translate the same virtual stack address to different physical pages. Predict which values should match when both processes call `YIELD`: `satp`, saved `user_sp`, or the user instruction layout?

## Implement a two-process scheduler

1. In `source/mm/vm.c`, add helpers to create a private page-table root with shared supervisor mappings and to release only its owned pages/tables. Map each process a user text page and a private stack page at the **same** virtual addresses. Do not free the kernel tables from either process.
2. In `source/kernel/user.c`, give each `process` an address-space root, an ID, a PC and saved `trap_frame`. `setup` initializes A and B with the same program but different initial arguments. In `source/abi/syscall.h`, add `YIELD=3`.
3. At `YIELD`, save the current frame **and next PC**. In `resume`, select a runnable process, switch its root (`satp` plus `sfence.vma`), and copy its saved frame back into the on-stack frame before returning to U-mode. Store exit status before making a process non-runnable. Switch away from a root before freeing it.
4. In `source/user/hello.S`, make each process print two labels with a yield between them. A yield here is cooperative, not timer preemption. A matching pair of messages alone doesn't prove isolation.

```bash
make -C source BUILD="$run/proc" qemu
```

Expect `A1`, `B1`, `A2`, `B2`, two `0x00` exits, and `both address spaces reclaimed`. Exit QEMU with **Ctrl+A, then x**.

## Compare actual address spaces

Launch the same build with `qemu-gdb`; attach `gdb-multiarch -q "$run/proc/kernel.elf"`. These breaks are at the raw dispatch entry, where `a0` points to the saved frame. Compare the two `satp` and `user_sp` values; do not use the live kernel `sp` as the user address.

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
detach
quit
```

**Exercise:** record the two pairs and explain why equal `user_sp` is consistent with isolation. `satp` must differ while the saved user stack address matches. If a process repeats its first label forever, inspect whether the saved yield PC advanced before resuming it. If B prints A's labels, inspect both saved frames and the initial arguments.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 07 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch07>) · [Previous 06](../06-user-mode/README.md) · [Next 08](../08-threads/README.md)
