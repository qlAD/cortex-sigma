# 04 · Traps and timers

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`2fa5476`](https://github.com/qlAD/cortex-sigma/tree/2fa5476ec265247e28a42078f11eca7332db1d24). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-04-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 2fa5476ec265247e28a42078f11eca7332db1d24 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 03’s result (reference `d725475`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: does every trap advance the PC?

An `ecall` is a synchronous exception: returning to the same PC would invoke it again. A timer interrupt can arrive between instructions; returning past the saved PC would skip work. Predict which of these paths should modify `sepc`.

## Implement it

1. In `source/boot/mstart.S`, delegate the S-mode `ecall` exception and supervisor timer interrupt to S-mode, and enable lower-privilege time access and Sstc. QEMU must expose the Sstc extension, which gives S-mode its own compare register.
2. Set `stvec` to `s_trap_entry` in `source/kernel/trap.c`. In `source/kernel/trap_entry.S`, save the integer register frame before calling C; restore that same frame and use `sret`, not a C return to the interrupted PC.
3. Dispatch using `scause`. For S-mode `ecall` (9), advance the saved PC by 4 (`ecall` is a 32-bit instruction). For the supervisor timer interrupt (`1<<63 | 5` on RV64), leave `sepc` unchanged. Read `time`, program `stimecmp` into the future, and enable `sie.STIE` and `sstatus.SIE`. Count exactly three observations and disable timer interrupts for the demo.

```bash
make -C source BUILD="$run/traps" qemu
```

You should see `S-mode ecall returned`, `received 3 supervisor interrupts`, then the normal idle message. Exit QEMU with **Ctrl+A, then x**. If QEMU rejects `sstc`, check its version and CPU properties; if the `ecall` never returns, first inspect the delegate and `sepc` paths.

## Observe the two causes

Start the same build with `qemu-gdb`, and use `gdb-multiarch -q "$run/traps/kernel.elf"`. At the dispatcher's entry, the CSRs still describe that trap. Look for 9 and `0x8000000000000005` respectively. Repeat the last timer check if you want to see further interrupts. **Exercise:** leave the saved PC unchanged in the interrupt case; explain why the four-byte fix for `ecall` is not a generic rule for faults or compressed instructions.

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
continue
p/x $scause
p/x $sepc
detach
quit
```

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 04 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch04>) · [Previous 03](../03-uart/README.md) · [Next 05](../05-sv39/README.md)
