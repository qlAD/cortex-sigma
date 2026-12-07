# Cortex-Σ · Learn OS by Building One

[简体中文](README.zh-CN.md) · [19 hands-on lessons](learn/README.md) · [Reproduce and debug](docs/reproducibility.md)

**Build a small RISC-V operating system from scratch, then run your own program from its disk.** Start at the first boot instruction, work through user mode, scheduling, and real swap, and finish with a shell that loads an ELF from a filesystem you built.

```text
cortex> run hello.elf
[shell] loaded from disk: hello.elf
[disk-app] data and bss OK
[shell] exit=0x07
cortex>
```

*Excerpt from a [recorded QEMU session](evidence/ch16/run01/shell-interactive.log). The prompt returns because the program exited back to the shell.*

## Try it before reading the course

Use Bash on **Ubuntu 26.04 on Linux or WSL 2**; on WSL, use the Linux filesystem. Use a checkout path without whitespace or commas. QEMU uses software emulation; no RISC-V hardware, KVM, or Docker daemon is required.

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv python3
git clone https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
bash scripts/quickstart.sh
```

If you already cloned the repo, skip `git clone` and run the last command from the repo root. At `cortex>`, type `ls`, `cat readme.txt`, and `run hello.elf`. Press **Ctrl+A, then x** to exit QEMU. The guest's `quit` only stops the shell. Each run uses a new build directory and a disposable disk image; don't point the kernel at a real disk. For a terminal-free check, run `bash scripts/quickstart.sh --check`.

## Start learning

- **[Build it from a blank repository](learn/README.md#build-track):** 19 lessons with implementation steps, experiments and checkable results. [Lesson 01](learn/01-setup/README.md) sets up the workspace and tools.
- **[Replay any lesson](learn/README.md#replay-track):** use the exact snapshot and checks for that lesson. Try [your first U-mode program](learn/06-user-mode/README.md), [real swap under a three-page budget](learn/13-swap/README.md), or [changing the disk ELF without rebuilding the kernel](learn/15-disk-elf/README.md).
- **[Read deeper](<Cortex-Σ 从零到一橙皮书.md#reading-paths>):** the Chinese Orange Book preserves the longer build narrative, source history, and course-project evidence. The English and Chinese lesson tracks stand on their own.

Cortex-Σ is a small teaching system in C and RISC-V assembly, built for QEMU `virt`. It does not run arbitrary Linux executables, promise POSIX compatibility, or support real hardware. The [validation guide](docs/reproducibility.md) explains the five integration checks, historical evidence, and what GDB and the paging benchmark measure separately.

Hit a problem? See [how to report a reproducibility issue](CONTRIBUTING.md). Third-party references and project authorization are recorded separately in the [notices](docs/third-party-notices.md).
