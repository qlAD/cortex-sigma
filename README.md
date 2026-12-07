# Cortex-Σ

从零编写的 RV64 教学操作系统，目标平台是 QEMU `virt`。开发主线在 `develop`；要按章学习或复跑历史实验，见[橙皮书的阅读路线和章节索引](<Cortex-Σ 从零到一橙皮书.md#chapter-index>)，不要用最新源码代替旧章快照。

## 在 WSL 2 中构建与启动

可复现基线为 **x86-64 WSL 2 / Ubuntu 26.04.1 LTS / QEMU 10.2.1 / RISC-V GCC 15.2.0**。[完整环境记录](evidence/ch01/env_version.log)包含 Binutils、GDB、Git、Make 和 Python 版本。以下命令在 Ubuntu 的 Bash 运行；建议把工程放在 Linux 文件系统中，并避免构建路径包含空格或逗号。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu qemu-system-misc gdb-multiarch python3

git clone --branch develop https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
make -C source BUILD=../build/quickstart qemu
```

已克隆的读者跳过 `git clone`，从仓库根目录运行 `make`。该目标会构建 `build/quickstart/kernel.elf`、在镜像不存在时创建 `build/quickstart/disk.img`，并启动三个 hart；看到 `[thread] shared address space reclaimed` 且两个线程都以 `status=0x00` 退出后，按 **Ctrl+A**、**X** 结束 QEMU。重复启动复用实验镜像；要复现首启，用新 `BUILD` 路径。不要把 `DISK` 指向真实块设备或其他系统的镜像。

本仓库使用上述 **WSL 2 原生工具链 + QEMU 软件模拟**作为替代复现方案，不提供已验证的 Dockerfile。不需要真机、KVM 或容器守护进程；串口和本机 GDB 可直接使用。其他 Ubuntu/QEMU 版本可能可用，但不属于上述取证基线；QEMU 必须支持 `rv64,sstc=true`，可选 Svade 对照另需 `svade` 和 `svadu` CPU 属性。

## 复跑验收

```bash
mkdir -p build &&
  check_dir=$(mktemp -d "$PWD/build/acceptance-XXXXXX") &&
  bash tests/ch16_demo.sh "$check_dir/logs"
```

脚本用独立的构建目录和临时磁盘，跑磁盘、文件系统、分页、文件 ABI 和 Shell 五组回归。GDB、可选 Svade、交互 Shell 和两组驻留预算基准见[第 16–17 章](<Cortex-Σ 从零到一橙皮书.md#lab-ch16>)。已归档日志只用于回看，不用其中的旧绝对路径启动本机 QEMU。课程交付与发布检查见[附录 E](<Cortex-Σ 从零到一橙皮书.md#appendix-e>)；第三方来源与许可见[清单](docs/third-party-notices.md)。

| 目录 | 用途 |
| --- | --- |
| `source/` | 内核源码、Makefile 与用户态验证程序 |
| `scripts/` | 保留的脚本目录；安装与运行入口见上文 |
| `tests/` | 正常、边界、异常和并发测试 |
| `benchmarks/` | 分页驻留预算基准 |
| `docs/` | 项目资料、第三方来源与许可、团队报告 |
| `evidence/` | 章节历史记录、回归输出与基准原始样本 |
