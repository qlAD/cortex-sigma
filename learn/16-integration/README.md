# 16 · Integration and evidence

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`d4067bd`](https://github.com/qlAD/cortex-sigma/tree/d4067bdf30e4a90452af29552a776ccee74998a4). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-16-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d4067bdf30e4a90452af29552a776ccee74998a4 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 15’s result (reference `8fce588`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: what can your evidence actually prove?

An integrated system is not a screenshot. A single image cannot demonstrate every build-time fault switch, and a passing serial self-test cannot prove a GDB observation that was never made. Make an evidence set that says **which revision, which build, which execution and which result**.

## Create an integration run

1. Read `tests/ch16_demo.sh`. It makes eight independent builds: disk, filesystem, paging, guard, NX, file ABI, pinned file ABI, and Shell. The host scripts provide five test groups. The fixture or expected failure in one group may be inappropriate for another; don't just hand them all the same `kernel.elf`.
2. Before running, check the source revision and whether it has local changes. Give the harness a new log directory; it captures the compiler options, executable hashes, tool versions, subprocess output and success markers. `gdb-multiarch --version` in the manifest is just version capture.
3. Add an acceptance case **without changing the kernel**: after the automatic checks, check one real interactive command in the Shell yourself and collect a separate note identifying the fixture. Then take one GDB reading with the exact ELF you boot. Keep these observations distinct from the automated summary.

```bash
git rev-parse HEAD
git status --short -- source tests
bash tests/ch16_demo.sh "$run/integration"
grep -F 'five QEMU host regressions passed' "$run/integration/summary.log"
```

Expect `[ch16] five QEMU host regressions passed; record GDB separately`. Inspect `manifest.log`, `shell.log`, `paging.log` and `fs.log`. The last also contains SMP, mutex handoff and address-space cleanup markers. **Exercise:** pick three claims (e.g. all harts reached S-mode, memory contents survived swapping, the visitor cannot read a private file). For each, name the log plus a specific line or host invariant that supports it. A claimed passing test missing from a summary is not evidence; follow the failed case's build and serial logs.

The archived paging verifier can report a missing `all anonymous words verified after paging` marker if preemption interrupts the user message. For the pinned snapshot, `python3 "$ref/scripts/learn.py" verify 16` replays the full suite using the kernel-reported thread exits instead of requiring that contiguous line. Its `compatibility.log` explains the temporary change to the host verifier; the integration `manifest.log` records the changed test during the run. `--tree` runs your own suite unmodified.

For the live check, build a Shell and fixture in this tree. Run `hello.elf` at `cortex>` and record the `0x07` exit separately; press **Ctrl+A, then x**.

```bash
shell_make() {
  make -C source BUILD="$run/live" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 "$@"
}
shell_make "$run/live/kernel.elf" shell-app &&
  python3 -B tests/ch15_shell.py "$run/live/shell-app.elf" --image "$run/live/shell.img" &&
  shell_make DISK="$run/live/shell.img" qemu
```

For independent GDB evidence, start `make -C source CPUS=3 FILE_DEMO=0 PAGING_DEMO=0 BUILD="$run/debug" qemu-gdb`, then `gdb-multiarch -q "$run/debug/kernel.elf"` in another terminal. Enter `target remote 127.0.0.1:1234`, then `info threads`: expect three virtual CPUs. `detach`, `quit` and exit QEMU. This shows the CPUs are present, not that a timer preempted them. Use the checks from [lesson 09](../09-preemption/README.md) for preemption.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 16 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch16>) · [Previous 15](../15-disk-elf/README.md) · [Next 17](../17-benchmark/README.md)
