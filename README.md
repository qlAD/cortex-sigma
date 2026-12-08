# Cortex-Σ · Learn OS by Building One

[橙皮书：从零实现操作系统](<Cortex-Σ 从零到一橙皮书.md#chapter-index>) · [复现与调试](docs/reproducibility.md)

从第一条 RISC-V 启动指令写到用户态、调度、真实换页和文件系统，最后让自己的 Shell 从磁盘加载 ELF。课程共 19 章，**橙皮书是唯一的课程文档**；在 GitHub 上可以直接打开每章的参考源码，也可以从源码 ZIP 或浅克隆中复跑，不必检出历史提交。

## 先跑起来 · Quickstart

在 Linux 或 WSL 2 的 Ubuntu 26.04 使用 Bash。WSL 请把项目放在 Linux 文件系统；路径不要含空格或逗号。QEMU 用软件模拟，不需要 RISC-V 真机、KVM 或 Docker。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv python3
# Ubuntu 的 qemu-system-riscv 软件包提供 qemu-system-riscv64 命令。
# 已下载源码时跳过 clone，从项目根目录运行 quickstart.sh。
git clone https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
bash scripts/quickstart.sh
```

在 `cortex>` 输入 `ls`、`cat readme.txt`、`run hello.elf`。程序以 `0x07` 退出后会回到提示符。按 **Ctrl+A、再按 x** 退出 QEMU；来宾的 `quit` 只结束 Shell。脚本使用一次性镜像，不要把内核指向真实磁盘。无终端时用 `bash scripts/quickstart.sh --check`。

## 开始学习

从[第 1 章](<Cortex-Σ 从零到一橙皮书.md#lab-ch01>)搭建工具链，或从[章节索引](<Cortex-Σ 从零到一橙皮书.md#chapter-index>)选一章复跑。`source/` 是最终版，`learn/NN-*/` 是各章的参考树；不要混用。遇到问题见[贡献与反馈](CONTRIBUTING.md)，授权范围见[第三方与许可说明](docs/third-party-notices.md)。
