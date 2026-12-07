# 02 · Boot without firmware

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`13eb921`](https://github.com/qlAD/cortex-sigma/tree/13eb9213858c19277a1da1d1c199100d2587d532). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-02-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 13eb9213858c19277a1da1d1c199100d2587d532 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 01’s result (reference `d926846`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: who runs before `s_main`?

With `-bios none`, your image is the first code that controls the guest after QEMU's reset stub. The starting hart (RISC-V hardware thread) is in M-mode; the C kernel should enter S-mode. Predict how you could prove it got there before you have a serial driver.

## Build it

1. In `source/linker.ld`, set `ENTRY(_start)`, place `.text.boot` first at RAM address `0x80000000`, and reserve aligned stack/BSS regions. Export `__stack_top`, `__bss_start`, `__bss_end`. `source/Makefile` compiles with a freestanding RV64 toolchain and links without the host CRT or libc; use `-mcmodel=medany` for addresses around `0x80000000`.
2. In `source/boot/entry.S`, mask M-mode interrupts, point `mtvec` at a park loop, park harts other than 0, set `sp`, and zero every doubleword of BSS. Only then transfer to `m_start`. A C prologue cannot run before its stack exists.
3. In `source/boot/mstart.S`, leave `satp` in bare mode. Configure an initial TOR PMP region that permits the S-mode kernel to access its RAM. Clear `mstatus.MPP` and set it to S (`01`), put `s_main` in `mepc`, and execute `mret`. `mret` uses **both** the address and previous privilege; jumping to the symbol alone would still be M-mode.
4. In `source/kernel/main.c`, write `BOOT_STAGE_S_READY` (`0x53324f4b`) to a volatile `boot_stage`, then idle. Build and check the ELF before running. Look for `Entry point address: 0x80000000` and the three symbols `_start`, `s_main`, `boot_stage`.

```bash
make -C source BUILD="$run/boot" all
riscv64-linux-gnu-readelf -h "$run/boot/kernel.elf"
riscv64-linux-gnu-nm "$run/boot/kernel.elf" | grep -E ' (_start|s_main|boot_stage)$'
make -C source BUILD="$run/boot" qemu
```

## Observe the otherwise silent boot

In QEMU press **Ctrl+A, then c** for its monitor. Enter `xp /1wx` followed by the **current** `boot_stage` address printed by `nm` (prefix the hex address with `0x`). Expect a single 32-bit word `0x53324f4b`, not four byte values in display order. Use `quit` in the QEMU monitor, or **Ctrl+A, then x**. This is QEMU's monitor, not a Cortex-Σ shell.

**Exercise:** change the constant in `source/kernel/boot.h`, use a different `BUILD`, and repeat the memory read. The new marker should change; revert the exercise or keep it on a separate branch before the reference check. If the value remains zero, check the current ELF, physical address, and `mepc`/PMP; silence alone is expected in this lesson.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 02 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch02>) · [Previous 01](../01-setup/README.md) · [Next 03](../03-uart/README.md)
