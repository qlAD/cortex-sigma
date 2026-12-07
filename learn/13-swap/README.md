# 13 · Demand paging and real swap

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`f9b9b26`](https://github.com/qlAD/cortex-sigma/tree/f9b9b26e830f950eed09e41ab2498cd7b80e73b3). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-13-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" f9b9b26e830f950eed09e41ab2498cd7b80e73b3 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 12’s result (reference `56fa5fd`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: where do the other three pages live?

The user touches six anonymous pages with a budget of three resident pages. First touch may allocate a zero page; touching an evicted page must restore bytes from disk. Predict the resident peak and what a protection fault must **not** do to disk or the page table.

## Implement it

1. In `source/abi/user_layout.h` reserve a six-page user window; have `source/user/paging.S` write distinguishable page patterns and read them back in a second pass. Keep the window separate from code and stacks. Do not map every anonymous page at program setup.
2. In `source/kernel/trap.c`, distinguish user load/store faults in that window from instruction faults and accesses outside it. In `source/mm/vm.c`, `vm_pager_fault` either installs a zero page or reads a saved page from its slot. Slot metadata uses `slot + 1`; zero means no backing. Valid anonymous leaves are U/R/W and not executable.
3. When the resident limit is reached, use a clock hand in `evict_anon`: a set A bit earns a second chance (clear A and invalidate the translation); an unaccessed victim is written to a slot before you clear its PTE and release its frame. After a successful swap-in, free the slot. One mapped page never simultaneously owns a stale backing slot in this lab. With Svade, the constrained A-bit fault on a resident page can be resolved without I/O.
4. On environment exit release mapped frames and any remaining slots. Build separate `PAGING_FAULT_TEST=1/2` variants for an out-of-window load and an instruction fetch from a non-executable page. Use the **lesson 13** host script; the current tree's later marker format is different.

```bash
make -C source BUILD="$run/paging" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=0 all
make -C source BUILD="$run/guard" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=1 all
make -C source BUILD="$run/nx" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=2 all
set -o pipefail
python3 -B tests/ch13_paging.py "$run/paging/kernel.elf" "$run/guard/kernel.elf" \
  "$run/nx/kernel.elf" | tee "$run/paging.log"
```

Read `paging.log`: `resident budget=3`, nonzero `in` and `out`, `peak=3`, both threads exiting with `status=0x00`, and physical pages returned. The host compares actual 4 KiB page patterns in changed slots and checks that the file area and scratch stayed intact. The two negatives reject with `(scause, stval) = (13, 0x20016000)` and `(12, 0x20010000)` without altering the disk. Exact eviction counts can depend on access observations; use the verifier's invariants. Only add `--svade` if your QEMU exposes both required CPU properties.

The original verifier above also expects `all anonymous words verified after paging` as contiguous text, but preemption can interrupt that character-by-character message. If the pinned snapshot fails with just that missing marker, use `python3 "$ref/scripts/learn.py" verify 13` to replay it in an isolated worktree. That replay uses the kernel-reported A exit status (the readback check must pass for A to exit `0x00`) and keeps the disk, counter, cleanup and fault checks. `--tree` instead runs your own tree's verifier as written.

**Exercise:** use the logs and `evict_anon` to explain why `out - in = 3` at the end of the workload before cleanup and why it does not mean there are still three slots leaked after exit. In lesson 17 you'll vary the budget with the benchmark interface introduced there. If the guest prints successful reads but the host finds wrong swap bytes, check PPN/sector conversion before changing the workload.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 13 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch13>) · [Previous 12](../12-filesystem/README.md) · [Next 14](../14-file-abi/README.md)
