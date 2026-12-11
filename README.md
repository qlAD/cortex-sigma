# Cortex-Σ · Learn OS by Building One

[Orange Book](book/src/README.md) · [Website](https://qlad.github.io/cortex-sigma/) · [Reproducibility](docs/reproducibility.md) · [中文首页](README.zh-CN.md)

Build a small RISC-V operating system from the first boot instruction to a shell
that loads your own program from disk. The course has 19 hands-on lessons; the
Orange Book is the only teaching text, and every lesson ships a complete,
independently runnable reference tree.

## Quickstart

Use Linux or WSL 2 with Ubuntu 26.04 and Bash. Keep the checkout on the Linux
filesystem, and avoid spaces or commas in the path. QEMU is fully emulated; no
RISC-V hardware, KVM, or Docker is required.

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv gdb-multiarch python3
# Ubuntu's qemu-system-riscv package provides qemu-system-riscv64.
git clone https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
bash scripts/quickstart.sh
```

At the `cortex>` prompt try `ls`, `cat readme.txt`, and `run hello.elf`.
A program exits with status `0x07` and returns to the prompt. Press **Ctrl+A,
then x** to leave QEMU; the guest `quit` command only stops the Shell. The script
uses a disposable image; never point the kernel at a real disk. Without a
terminal use `bash scripts/quickstart.sh --check`.

## Learn

Read the [online Orange Book](https://qlad.github.io/cortex-sigma/book/), or start
with [lesson 1](book/src/lessons/01-setup.md) to install the toolchain and
create an empty learning repository. The [chapter index](book/src/README.md#chapter-index)
replays any lesson. `source/` is the final kernel; `course/lessons/` contains
the per-chapter reference trees. Do not mix them.

## Project layout

```text
source/        Final kernel and user workloads
course/        Manifest and runnable lesson snapshots
book/          Orange Book source (rendered to dist/, site/, or build/mdbook/)
web/           Static site templates, styles, scripts, and vendored assets
site/          Generated website (not committed)
tests/         Tooling tests, QEMU regressions, shared fixtures
benchmarks/    Host measurements
tools/         Course, book, and artifact tooling
docs/          Engineering documentation and course records
evidence/      Historical experiment logs
```

Common tasks:

```bash
make check-fast     # book links, tooling tests, patch chain
make check-course   # verify all 19 lessons in QEMU
make check-current  # quickstart plus five host regressions
make check          # everything above
make book           # dist/orange-book.md; HTML=1 requires mdBook
make web            # site/ with the home page and online Orange Book
make check-web      # website builder tests
make clean          # preview disposable build directories
```

## Contributing and licenses

Read [CONTRIBUTING.md](CONTRIBUTING.md) before editing a lesson or the book.
Source code is licensed under MIT ([LICENSE](LICENSE)); the Orange Book and
project documentation are licensed under CC BY-SA 4.0
([LICENSE-DOCS](LICENSE-DOCS)). Course submission records under
`docs/course/` are not covered by those licenses. See
[third-party notices](docs/third-party-notices.md).
