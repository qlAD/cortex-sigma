# 06 · Your first user program

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`ea5891c`](https://github.com/qlAD/cortex-sigma/tree/ea5891ce73e76d3fc9e50c7415db77cba07d1799). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-06-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" ea5891ce73e76d3fc9e50c7415db77cba07d1799 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 05’s result (reference `b4b6292`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: how can user code print without touching the UART?

Build an ABI small enough to see the entire round trip. `a7` is the syscall number; `a0` carries the first argument or result. `PUTCHAR=1`, `EXIT=2`, unknown calls return `-38` (`ENOSYS`). User code cannot access the supervisor UART directly; the kernel performs that operation on its behalf.

## Implement it

1. In `source/user/hello.S` and `user.ld`, build a user ELF at virtual address `0x20000000`. Keep its image small; the Makefile extracts its loadable contents into `user.bin`, and `source/kernel/user_image.S` embeds that blob in the kernel. **This is not disk loading.**
2. In `source/kernel/user.c`, copy the image into a user R/X page, provide a separate user R/W stack, and preserve the kernel mappings. Synchronize instruction fetch after copying executable bytes. Set the initial user PC and stack; `user_enter` switches to U-mode by preparing `sepc`, clearing `sstatus.SPP`, then `sret`.
3. Delegate U-mode `ecall` (cause 8). Save the user stack pointer and registers, switching to the kernel stack with the `sscratch` exchange in `trap_entry.S`. Dispatch by `a7`. For unknown or returning calls, put the result in saved `a0` and advance `sepc` by 4. Exit enters the kernel's terminal path in this lesson, not a userspace scheduler.
4. Have `hello.S` first call unknown number `0x7f` and assert `-38`, then print one byte at a time through `PUTCHAR` and exit 0. Keep syscall constants shared in `source/abi/syscall.h`.

```bash
make -C source BUILD="$run/user" all
riscv64-linux-gnu-readelf -h -lW "$run/user/user.elf"
make -C source BUILD="$run/user" qemu
```

Expect an ELF with RISC-V entry `0x20000000`, then `entering U-mode`, `ABI v0 self-test passed`, `exit status=0x00`. Use **Ctrl+A, then x** after the exit message. **Exercise:** append `\n[user] my first program` to the assembly message, keeping the original success line and newline. Build into a new directory and check that both lines precede exit.

## Prove the first trap came from U-mode

Use `qemu-gdb` on the same build and `gdb-multiarch -q "$run/user/kernel.elf"` in another terminal. At dispatch, expect `scause=8`, `SPP=0` and `a7=0x7f`. At the next user instruction expect `a0=0xffffffffffffffda` (RV64 signed −38). The kernel's GDB symbol file need not contain user symbols; get those addresses with `objdump` on `user.elf`. If the user faults immediately, check U/R/X versus U/R/W permissions and the faulting VA before blaming the ABI.

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8
continue
p/x $scause
p/x ($sstatus & 0x100)
p/x $a7
set $return_pc = $sepc + 4
hbreak *$return_pc
continue
p/x $a0
detach
quit
```

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 06 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch06>) · [Previous 05](../05-sv39/README.md) · [Next 07](../07-processes/README.md)
