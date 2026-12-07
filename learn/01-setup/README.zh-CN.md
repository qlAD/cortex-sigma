# 01 · 工具链与空仓库

[课程目录](../README.zh-CN.md) · [English](README.md)

## 为什么要先确认编译目标？

宿主机运行 Bash 和构建工具；来宾在 QEMU 中运行 RV64 指令。我们需要的是一个不依赖操作系统的 RISC-V ELF，不是给宿主运行的程序。先预测交叉编译器的 `-dumpmachine` 会显示什么。本课不需要 RISC-V 真机、GitHub 账号或 Docker 守护进程。

## 准备宿主机

在 Linux 或 WSL 2 的 Ubuntu 26.04 里使用 Bash。在 Windows 上可先在 PowerShell 执行 `wsl --list --verbose`，确认 Ubuntu 的版本列显示 `2`。将工程放在 Linux 文件系统（例如 `~/os-labs`），路径不要含空格或逗号。安装并检查工具：

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv gdb-multiarch python3
git --version
riscv64-linux-gnu-gcc -dumpmachine
qemu-system-riscv64 --version
```

GCC 应报告 `riscv64-linux-gnu`。用 `nm` 和 `readelf` 检查目标 ELF；用 `gdb-multiarch` 通过 QEMU 调试来宾。从第 04 课起 QEMU 需要支持 `rv64,sstc=true`。实测版本见[环境与排错说明](../../docs/reproducibility.md)。若目标是 x86-64，先检查交叉编译器的可执行文件名，不要先改目标选项。

## 建立自己的学习仓库

**参考仓库**与**学习仓库**分开。到全新的空目录建立三个占位文件并忽略构建产物。Git 不记录空目录，`.gitkeep` 是普通文件，不是 Git 指令。下面的一次性提交身份不会修改全局 Git 配置。只想跳课复跑，可以在克隆后停下；参考仓库也能检查宿主工具是否就绪。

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

确认 `main`、`develop` 指向初始提交，当前处于 `develop`，工作区干净。三个目录此时只有占位文件：本课刻意没有可启动的内核。后续在自己的学习仓库提交各课，改用自己的提交身份，并保留 `$ref` 供下一课使用。**练习：** 在 `build/` 创建一个临时文件，用 `git check-ignore build/tool-check` 验证它会被忽略，并解释它为什么不应出现在源码补丁里。

```bash
git status --short --branch
git branch -v
git ls-files
mkdir -p build
touch build/tool-check
git check-ignore build/tool-check
python3 "$ref/scripts/learn.py" verify 01 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch01>) · [下一课 02](../02-boot/README.zh-CN.md)
