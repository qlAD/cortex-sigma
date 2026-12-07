# 15 · Shell and executable files

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`8fce588`](https://github.com/qlAD/cortex-sigma/tree/8fce5888fea38dd5e08eeb78cd8818010f916162). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-15-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 8fce5888fea38dd5e08eeb78cd8818010f916162 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 14’s result (reference `6181341`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: what lets one kernel run a different program without being linked again?

This is the other route to U-mode. Lesson 06 embedded bytes in the kernel; now the kernel reads an executable from CortexFS. Predict what should change when you replace the file: the application ELF and image, or the kernel ELF? The command loop runs in **S-mode**, not as a POSIX userspace shell.

## Implement it

1. Enable polled UART receive and read a bounded command line in `source/kernel/shell.c`. Support `ls`, `cat NAME`, `run NAME`, `quit`; separate directory visibility from read permission. `run` uses the shell's visitor identity, not an unrestricted loader.
2. In `source/kernel/elf_load.c`, check read permission, then validate a static little-endian RV64 ELF64 executable. This format supports exactly two page-aligned loadable segments at the teaching ABI addresses, one RX and one RW, each at most one page. Require the entry to lie in file-backed code bytes. Validate file and memory bounds before allocating or copying. Zero the difference between file size and memory size so `.bss` starts zero.
3. Map a separate U-mode stack and enter the program. Save the caller's kernel context, use the same `PUTCHAR`/`EXIT` ABI, and on user exit restore the shell, switch away from the user root, then free its resources. Fail with a readable error on an unsupported or unreadable file instead of transferring control.
4. Use `source/user/disk_app.S` and `disk_app.ld` to create a program checking an initialized word (`42`) and a zero word. Build a fixture using the existing host writer; `hello.elf` is the on-disk name of `shell-app.elf`.

```bash
shell_make() {
  make -C source BUILD="$run/shell" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 "$@"
}
shell_make "$run/shell/kernel.elf" shell-app
riscv64-linux-gnu-readelf -h -lW "$run/shell/shell-app.elf"
python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --kernel "$run/shell/kernel.elf"
sha256sum "$run/shell/kernel.elf" >"$run/kernel-before.sha256"
```

The automatic test checks listings, permission denial, invalid and missing files, two `0x07` exits, and unchanged image bytes. To try it yourself, launch the next block, wait at `cortex>`, and type `ls`, `cat readme.txt`, `cat private.txt`, `run bad.elf`, `run hello.elf` twice. Expect the two denials/errors, then `[shell] loaded from disk: hello.elf`, `[disk-app] data and bss OK`, `[shell] exit=0x07`, and a new prompt each time. `quit` stops the guest Shell; **Ctrl+A, then x** exits QEMU.

```bash
python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --image "$run/original.img" &&
  shell_make DISK="$run/original.img" qemu
```

## Replace just the program

In this isolated source tree edit `source/user/disk_app.S`: append `[disk-app] built in lesson 15\n` inside the existing message string, preserving the original `data and bss OK\n`. Compare ELF `LOAD` entries (`readelf -lW`); the writable one has more memory bytes than file bytes because `.bss` is not stored in the file. Rebuild only `shell-app`, check the previous kernel hash, and prepare a **different** image. Run `hello.elf` again and check for the extra line and exit `0x07`.

```bash
shell_make shell-app && sha256sum -c "$run/kernel-before.sha256" &&
  python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --image "$run/changed.img" &&
  shell_make DISK="$run/changed.img" qemu
```

If the new line doesn't appear, check which `DISK` you passed. If `invalid ELF` appears, check segment addresses, lengths, and flags; the loader deliberately rejects arbitrary Linux ELF files. The fixture writer refuses (rather than overwrites) an existing image. The [root quickstart](../../README.md) offers the same experience on the current version; the lab uses the fixed lesson snapshot.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 15 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch15>) · [Previous 14](../14-file-abi/README.md) · [Next 16](../16-integration/README.md)
