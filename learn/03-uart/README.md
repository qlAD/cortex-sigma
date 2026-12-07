# 03 · UART, assertions and GDB

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`d725475`](https://github.com/qlAD/cortex-sigma/tree/d72547575bd4d126d3381d7ba07b326f0fb3cc24). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-03-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d72547575bd4d126d3381d7ba07b326f0fb3cc24 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 02’s result (reference `13eb921`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: how do you distinguish silence from failure?

The boot marker gives one bit of progress. A polled UART gives you a timeline; a deliberate failure tells you whether an assertion remains visible even when the kernel cannot proceed. Before building, predict which messages should and should not appear in the panic image.

## Implement it

1. In `source/drivers/uart.c`, treat QEMU `virt`'s 16550 registers at `0x10000000` as volatile byte MMIO. `uart_putc` waits for the transmit holding register empty bit (`LSR & 0x20`) and writes a byte at offset zero. Configure 8N1 in `uart_init`; map newline to CRLF for a readable serial terminal. `uart_puts` only loops over characters.
2. In `source/kernel/panic.h` and `.c`, expose `KASSERT`: evaluate the expression once, stringify it on failure, and log the file and line via UART. Print the line as decimal without libc, then park. Do not return to code whose assumptions failed.
3. Initialize UART first in `s_main`. Build once with the normal self-check and once with `PANIC_TEST=1` so the forced assertion runs. This flag changes compilation; reusing a build directory could leave the previous object in place.

```bash
make -C source BUILD="$run/normal" PANIC_TEST=0 qemu
make -C source BUILD="$run/panic" PANIC_TEST=1 qemu
```

Each `qemu` invocation runs until **Ctrl+A, then x**. In the normal run look for `reached S-mode` and `assertions passed; entering idle`, without `[panic]`. In the forced variant look for `ch03 forced panic`, without the final normal marker. The exact source line is deliberately not a check.

## Debug one live boot

Run `make -C source BUILD="$run/normal" qemu-gdb` in a separate terminal (use the same absolute `$run`). Start GDB with the matching ELF, then enter:

```bash
gdb-multiarch -q "$run/normal/kernel.elf"
```

```gdb
target remote 127.0.0.1:1234
hbreak s_main
continue
x/i $pc
detach
quit
```

At the breakpoint the S-mode start is just about to initialize UART. **Exercise:** compare stopping at `s_main` to waiting for a serial line: which works if the driver itself hangs? After detaching, exit QEMU. If GDB cannot connect, check that QEMU is running in debug mode and TCP 1234 is free on loopback; do not use a stale ELF's symbols.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 03 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch03>) · [Previous 02](../02-boot/README.md) · [Next 04](../04-traps/README.md)
