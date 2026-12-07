# 01 · Tools and a blank repository

[Course](../README.md) · [简体中文](README.zh-CN.md)

## Why does the compiler target matter?

Your host runs Bash and the build tools; your guest runs RV64 instructions under QEMU. The build must emit a freestanding RISC-V ELF, not an executable for the host. Predict what `-dumpmachine` will report for the cross compiler. You don't need RISC-V hardware, a GitHub account, or a Docker daemon.

## Prepare the host

Use Bash in Ubuntu 26.04 on Linux or WSL 2. On Windows, `wsl --list --verbose` in PowerShell should show `2` for your Ubuntu distro. Work in its Linux filesystem (e.g. `~/os-labs`), with no spaces or commas in paths. Install and check the tools:

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv gdb-multiarch python3
git --version
riscv64-linux-gnu-gcc -dumpmachine
qemu-system-riscv64 --version
```

Expect `riscv64-linux-gnu` from GCC. `nm` and `readelf` inspect the target binary; `gdb-multiarch` debugs it through QEMU. QEMU must support `rv64,sstc=true` from lesson 04 onwards. See the [environment and troubleshooting notes](../../docs/reproducibility.md) for tested versions. If the target is x86-64, check the compiler's executable name before changing any flags.

## Create your working repository

Keep a **reference clone** and a **learner repo** separate. From an empty, new directory, create the three tracked skeleton files and ignore build results. Git does not track empty directories: `.gitkeep` is an ordinary file, not a Git directive. The one-off commit identity below does not set your global Git identity. If you only want to replay lessons, you can stop after cloning; the automatic check on the reference clone still checks the tools.

```bash
git clone https://github.com/qlAD/cortex-sigma.git
ref=$(realpath cortex-sigma)
mkdir cortex-learner && cd cortex-learner
git init -b main
mkdir source tests benchmarks
touch source/.gitkeep tests/.gitkeep benchmarks/.gitkeep
printf '%s\n' '~$*' '*.swp' '.DS_Store' 'Thumbs.db' '/build/' '/out/' '*.o' '*.d' >.gitignore
git add .gitignore source tests benchmarks
git -c user.name='OS Learner' -c user.email=learner@example.invalid \
  -c commit.gpgSign=false commit -m 'Lesson 01: course skeleton'
git switch -c develop
```

Check that `main` and `develop` point to the initial commit, `develop` is checked out, and the working tree is clean. The three directories are initially empty apart from placeholders: there is deliberately no kernel to boot yet. Later, make lesson commits on your learner repo; use your own identity for those commits. Keep `$ref` for the next lesson. **Exercise:** create a throwaway file under `build/`, verify `git check-ignore build/tool-check` reports it, and explain why that file must not appear in a source patch.

```bash
git status --short --branch
git branch -v
git ls-files
mkdir -p build
touch build/tool-check
git check-ignore build/tool-check
python3 "$ref/scripts/learn.py" verify 01 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch01>) · [Next 02](../02-boot/README.md)
