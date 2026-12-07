# Cortex-Σ · Learn OS by Building One

[English](README.md) · [19 节动手课](learn/README.zh-CN.md) · [复现与调试](docs/reproducibility.md)

**从零写一个 RISC-V 操作系统，再用它从磁盘运行你自己的程序。** 从第一条启动指令出发，动手实现用户态、调度和真实换页，最后让 Shell 从你搭建的文件系统装载 ELF。

```text
cortex> run hello.elf
[shell] loaded from disk: hello.elf
[disk-app] data and bss OK
[shell] exit=0x07
cortex>
```

*节选自一次[实际 QEMU 会话](evidence/ch16/run01/shell-interactive.log)。程序退出后返回 Shell，所以提示符再次出现。*

## 先跑起来，再读课程

使用 **Linux 或 WSL 2 中的 Ubuntu 26.04**，在 Bash 中操作。WSL 请选择 Linux 文件系统；仓库路径不要含空格或逗号。QEMU 用软件模拟，不需要 RISC-V 真机、KVM 或 Docker 守护进程。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv python3
git clone https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
bash scripts/quickstart.sh
```

已克隆的读者跳过 `git clone`，从仓库根目录运行最后一条命令。在 `cortex>` 输入 `ls`、`cat readme.txt`、`run hello.elf`。按 **Ctrl+A、再按 x** 退出 QEMU；来宾的 `quit` 只结束 Shell。每次运行都用新构建目录和一次性磁盘，不要把内核指向真实磁盘。无终端时用 `bash scripts/quickstart.sh --check` 检查。

## 开始学习

- **[从空仓库一步步实现](learn/README.zh-CN.md#build-track)：** 19 课都有实现步骤、实验和可检查的结果。[第 01 课](learn/01-setup/README.zh-CN.md)准备工作区和工具。
- **[选一课独立复跑](learn/README.zh-CN.md#replay-track)：** 使用当课的固定版本及验证器。可先做[第一个 U 态程序](learn/06-user-mode/README.zh-CN.md)、[三页预算下的真实换页](learn/13-swap/README.zh-CN.md)，或[不重编内核，替换磁盘 ELF](learn/15-disk-elf/README.zh-CN.md)。
- **[深读橙皮书](<Cortex-Σ 从零到一橙皮书.md#reading-paths>)：** 它保留更长的构建叙事、源码历史与课程验收证据。中英两套讲义可独立完成，无需先读本书。

Cortex-Σ 是用 C 和 RISC-V 汇编编写的 QEMU `virt` 教学系统，不支持任意 Linux 可执行文件，不承诺 POSIX 兼容或真机运行。[复现指南](docs/reproducibility.md)解释五组集成回归、历史证据，以及 GDB 和分页基准各自能验证什么。

遇到问题？看[怎样报告复现问题](CONTRIBUTING.md)。第三方引用和项目自身的授权状态分别在[许可说明](docs/third-party-notices.md)中记录。
