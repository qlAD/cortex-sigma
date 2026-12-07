# 08 · Shared address spaces and threads

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`1ccc007`](https://github.com/qlAD/cortex-sigma/tree/1ccc0078fa4786e2ce29364736d528cc61a1869c). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-08-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 1ccc0078fa4786e2ce29364736d528cc61a1869c && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 07’s result (reference `3798361`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: what changes when you share a root but not a context?

In lesson 07 each schedulable context owned a root. Now two threads share code and a data page but need independent register frames and disjoint user stacks. Predict what A's exit may free while B is still running.

## Implement it

1. In `source/kernel/user.c`, split state into an `address_space` with a root and reference count, and `thread` records with PC, frame and stack VA. `space_init` constructs the common image/data mappings. Map two separate user stacks into the **same** root, rather than mapping one VA differently for each thread.
2. Attach A and B to this space with `refs=2`. In `source/user/hello.S`, have A write shared state A1 and yield, B read/advance it to B2 and yield, then finish the sequence with B3 after A has exited. User code is still a fixed demo, not a general thread creation API.
3. On exit, release only the caller's stack mapping (see `vm_space_unmap_stack`) and decrement with `space_put`. Only the last exit can destroy the shared address space. Switch to the kernel root before `vm_space_destroy` frees the old tables; make the frame/PC switch independently of memory ownership.

```bash
make -C source BUILD="$run/threads" qemu
```

Expect `refs=2`, `A1`, `B2`, A exits with `refs=1`, `B3`, B exits with `refs=0`, then `shared address space reclaimed`. Both statuses are `0x00`. Use **Ctrl+A, then x** after the last marker.

## Observe sharing and the final destructor

On the same build run `qemu-gdb`, attach `gdb-multiarch -q "$run/threads/kernel.elf"`, and compare the two yielding threads with lesson 07. This time `satp` must match and the saved stack VAs must differ. The final destructor sees `refs=0` after the active root is switched away. **Exercise:** explain where B would first fail if A freed the shared root instead of just its own stack. A nonzero ref after the last exit or a trap when B resumes points to a lifetime error, not a wrong print string.

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
hbreak *vm_space_destroy
continue
p shared_space.refs
p/x $satp
detach
quit
```

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 08 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch08>) · [Previous 07](../07-processes/README.md) · [Next 09](../09-preemption/README.md)
