# 09 · Timer preemption and multiple harts

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`7a157aa`](https://github.com/qlAD/cortex-sigma/tree/7a157aa77d9a8c9fb66a4ab039491b371fbec46b). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-09-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 7a157aa77d9a8c9fb66a4ab039491b371fbec46b && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 08’s result (reference `1ccc007`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: does successful multitasking prove multiple cores are needed?

A timer can preempt a non-yielding user thread on **one** hart. Additional harts are different execution resources; this lesson brings them online but still schedules the demo user workload on the boot hart. Predict which observations will change between `CPUS=1` and `CPUS=3`.

## Implement it

1. In `source/boot/entry.S` reserve per-hart stacks indexed by `mhartid`; set M→S return targets for the primary and secondary paths. In `source/kernel/smp.c`, publish the kernel root and readiness before secondaries use it. Pair the publication with release/acquire operations; a volatile load is not the memory-ordering contract.
2. Make each secondary activate the published Sv39 root and announce its S-mode hart ID before entering its idle path. Do not let secondaries reinitialize the boot hart's data.
3. In `trap.c`, recognize a timer interrupt that interrupted U-mode by inspecting `SPP`. Save/restore the user frame and call `user_preempt(frame, pc)` with the **same interrupted PC**, then arm the next deadline. Keep the +4 rule for synchronous `ecall`, not for this path.
4. In `user.c`, reuse `pick_next`/`resume` for preemption; make the user program spend time in a bounded busy loop without depending on `YIELD` for the change of context.

```bash
make -C source BUILD="$run/one" CPUS=1 qemu
make -C source BUILD="$run/three" CPUS=3 qemu
```

Use **Ctrl+A, then x** after each `shared address space reclaimed`. Expect hart `{0}` in the first run and `{0,1,2}` in the second, with A1/B1/A2/B2 and two zero exits in both. Thread exit lines and online announcements can interleave; count harts and check milestones rather than comparing an entire serial log.

## Check the preemption cause, not just the output

Use `CPUS=3 BUILD="$run/three" qemu-gdb` with the same Make invocation and attach `gdb-multiarch -q "$run/three/kernel.elf"`. At both `user_preempt` stops following timer interrupts, expect cause `0x8000000000000005`, with PC passed in `a1` equal to `sepc`. **Exercise:** using the one-hart run as a control, explain why the result is evidence for time sharing, not a speedup or cross-hart user scheduling.

```gdb
target remote 127.0.0.1:1234
info threads
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
continue
p/x $scause
p/x $sepc
p/x $a1
detach
quit
```

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 09 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch09>) · [Previous 08](../08-threads/README.md) · [Next 10](../10-locks/README.md)
