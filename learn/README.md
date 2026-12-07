# Learn OS by Building One

[简体中文](README.zh-CN.md) · [Project home](../README.md) · [Toolchain and debugging](../docs/reproducibility.md)

Build what sits between a reset instruction and `cortex> run hello.elf`. No Linux kernel in the guest, no firmware library to hide the M-to-S handoff, and no need for RISC-V hardware. Every lesson gives you a mechanism to implement or investigate, a lab, an observable check, and a way to diagnose failures.

## Before you start

Use Ubuntu 26.04 on Linux or WSL 2. [Lesson 01](01-setup/README.md) installs the RV64 GCC/binutils, QEMU, GDB, Git, Make, and Python. You should be able to read short C functions and a little assembly. While reading this course, keep three distinctions in mind: host commands vs. guest commands; physical addresses vs. virtual addresses; an integer register at trap entry vs. a value in its saved frame. `readelf` describes **the file**; QEMU and GDB show **the running guest**.

<a id="build-track"></a>

## Build track: start from an empty repo

1. Set up a reference clone and a separate learner repository as in [lesson 01](01-setup/README.md). Don't build inside the Windows filesystem or a path containing whitespace or commas.
2. Follow lessons 02–17 in order. Implement the steps, run the lesson's commands **in your own tree**, and keep the expected marker semantics. `python3 "$ref/scripts/learn.py" verify 06 --tree "$PWD"` is an example that tests the learner tree, not the answer. Keep an agreed baseline before experimenting with a different scheduler, message or layout. Finish with the release rehearsal and design exercise in 18–19.
3. Commit your progress locally. Put optional modifications that change the reference behavior on a separate branch/worktree. You do not need to copy the reference Git history into your learner repo or push anything.

<a id="reference-patches"></a>

### Check a solution or catch up

Each code stage has a patch derived from two immutable commits, covering only `source/`, `tests/` and `benchmarks/`. It contains the full reference implementation for that stage, not your reports, evidence, or Git config. First read/try the implementation; then inspect or apply the reference delta **only from a compatible baseline**. For example, from your learner repo after lesson 05, with `$ref` set to the absolute path of your reference clone:

```bash
patch_file=$(mktemp)
python3 "$ref/scripts/learn.py" patch 06 >"$patch_file" &&
  git apply --stat "$patch_file" &&
  git apply --check "$patch_file" &&
  git apply "$patch_file"
```

To inspect rather than apply, stop after producing the patch. If the check fails, keep your work: compare the changed files or replay lesson 06 at its immutable reference snapshot. Do not reset or force-apply over your implementation. Use the patch matching your next lesson number; 01 starts from an empty tree, and 18–19 do not have a source delta.

<a id="replay-track"></a>

## Replay track: jump to any lesson

Use a full clone (if shallow, run `git fetch --unshallow`). Run a lesson's worktree setup from the reference clone root, not from a different old checkout. Each lesson has its own end snapshot and uses that snapshot's Makefile and tests. Those trees predate this course: keep the docs open in the reference clone or on GitHub. Never point an early course build at a recent image or mix incompatible build flags in one `BUILD`.

```bash
python3 scripts/learn.py list
python3 scripts/learn.py verify 13
python3 scripts/learn.py chain
python3 scripts/learn.py verify --all
```

`verify` without `--tree` creates isolated reference worktrees, checks the evidence, and prints the exact log directory under `build/`. `chain` checks all lesson patches starting with the lesson 01 skeleton in a new repository. Neither writes to your current source tree. The commands do not replace the live GDB and TTY exercises or the design answers. See [reproducibility](../docs/reproducibility.md) for exit keys and tool versions.

## All 19 lessons

| Phase | Lesson | Completion signal |
| --- | --- | --- |
| Boot | [01 · Tools and a blank repo](01-setup/README.md) | RISC-V compiler target and a clean skeleton repo |
| Boot | [02 · Boot without firmware](02-boot/README.md) | Read a marker set by the supervisor kernel |
| Boot | [03 · UART and GDB](03-uart/README.md) | Normal serial output, distinct forced panic, debug breakpoint |
| Privilege and memory | [04 · Traps and timers](04-traps/README.md) | S-mode `ecall` returns; three timer interrupts |
| Privilege and memory | [05 · Physical pages and Sv39](05-sv39/README.md) | Alias reads and writes agree; zero VA faults |
| Privilege and memory | [06 · Your first user program](06-user-mode/README.md) | U-mode `ecall`, −38 from an unknown call, exit 0 |
| Scheduling | [07 · Processes](07-processes/README.md) | Different roots at the same stack VA |
| Scheduling | [08 · Threads](08-threads/README.md) | Shared root, distinct stacks, final release |
| Scheduling | [09 · Preemption and harts](09-preemption/README.md) | A timer switches user work even on one hart |
| Scheduling | [10 · Atomics and locks](10-locks/README.md) | Both counters agree and B wakes owning the mutex |
| Disk | [11 · Virtio block I/O](11-virtio/README.md) | Real sector bytes survive reboot within the layout bounds |
| Disk | [12 · CortexFS](12-filesystem/README.md) | Same disk mounts again; permissions and bounds hold |
| Disk | [13 · Demand paging and swap](13-swap/README.md) | Six pages round-trip with a resident peak of three |
| Disk | [14 · The user file ABI](14-file-abi/README.md) | Valid buffers round-trip; invalid memory/rights fail |
| Disk | [15 · Shell and executable files](15-disk-elf/README.md) | Change the disk program and keep the same kernel hash |
| Evidence | [16 · Integration](16-integration/README.md) | Five host checks plus separate live observations |
| Evidence | [17 · Compare two residency budgets](17-benchmark/README.md) | Correctness gate, raw samples, and count-based comparison |
| Release and design | [18 · Release and hotfix rehearsal](18-release/README.md) | Local tags identify the right merge points and fixes return |
| Release and design | [19 · Compare three kernel designs](19-architecture/README.md) | Explain the same workload's boundaries with evidence and predictions |

The [Orange Book](<../Cortex-Σ 从零到一橙皮书.md#chapter-index>) preserves additional implementation detail and original evidence (Chinese). It is optional for every lesson above.
