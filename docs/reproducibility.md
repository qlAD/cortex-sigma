# Reproducibility and debugging · 复现与调试

[项目首页](../README.md) · [橙皮书章节索引](../book/src/README.md#chapter-index)

## Tested host / 已取证的宿主

The recorded baseline is **x86-64 WSL 2 / Ubuntu 26.04.1 LTS / QEMU 10.2.1 / RISC-V GCC 15.2.0**. The [environment record](../evidence/ch01/env_version.log) includes Binutils, GDB, Make and Python. Ubuntu 26.04 on WSL 2 or Linux uses the same package installation; other releases and hosts are not claimed as tested. No real RISC-V hardware, KVM or local containers are required. The CI workflow specifies an Ubuntu user space; it is not a supported Docker distribution of Cortex-Σ.

记录基线为 **x86-64 WSL 2 / Ubuntu 26.04.1 LTS / QEMU 10.2.1 / RISC-V GCC 15.2.0**，其余工具见[环境记录](../evidence/ch01/env_version.log)。其他版本可能可用，但不是取证基线。原生 Linux/WSL 流程不需要 KVM、真机或容器守护进程；仓库不随附面向用户的 Docker 镜像。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv gdb-multiarch python3
```

## Current tree / 当前源码

`bash scripts/quickstart.sh` runs the prepared Shell fixture. The original **non-Shell demo** is still available; run this from the repository root once with a new `BUILD` name. Both variants boot three harts. In the non-Shell demo, success includes both threads exiting with `status=0x00` and `[thread] shared address space reclaimed`.

原来的**非 Shell 演示**仍可按下方命令启动。用新的 `BUILD` 复现首启；重复使用该路径会保留上次的磁盘。两个版本都启动三个 hart。非 Shell 版要看到两个线程均以 `status=0x00` 退出并回收共享地址空间。不要把 `DISK` 指向真实设备或其他系统的镜像。

```bash
make -C source BUILD=../build/kernel-demo qemu
```

For all five host regressions on the current tree, use a fresh log directory:

用新的日志目录复跑当前源码的五组宿主回归：

```bash
mkdir -p build &&
  check_dir=$(mktemp -d "$PWD/build/acceptance-XXXXXX") &&
  bash tests/qemu/test_full_system.sh "$check_dir/logs"
```

The script builds eight variants; it checks disk, filesystem, paging, file ABI and Shell using independent output and fixture disks. It records tool versions including GDB, not a GDB session.

八种构建覆盖磁盘、文件系统、分页、文件 ABI 和 Shell 五组回归，各自的产物和磁盘隔离。[第 16、17 章](../book/src/lessons/16-integration.md#lab-ch16)区分自动回归、交互、调试和计时。[第 13 章](../book/src/lessons/13-swap.md#lab-ch13)可选 Svade 对照另需 `svade`、`svadu`；常规课程从第 04 章起要求 `rv64,sstc=true`。

## Course trees and archival evidence / 章节源码与历史证据

```bash
python3 -m tools.course list
python3 -m tools.course verify 06
python3 -m tools.course verify --all
python3 -m tools.course chain
```

`verify` uses the chapter tree in this checkout, including local edits; use `--tree` with a single chapter to check a learner's implementation. `chain` checks that the diffs computed from adjacent chapter directories compose from the blank skeleton. Neither command requires the repository's commit history; a source ZIP also works with the listed tools.

`verify` 默认检查本仓库 `course/lessons/` 下的章节源码，包含本地改动；`--tree` 检查自己的单章实现。`chain` 独立检查相邻章目录的即时差异从空骨架能逐章应用。两者的日志都写入 `build/` 下的新目录；不覆盖 `evidence/`，不使用旧日志里的绝对路径。课程交付和证据清单见[橙皮书附录 E](../book/src/appendices/e-evidence-and-release.md#appendix-e)。

## Troubleshooting / 排错

| Symptom / 现象 | Check / 检查 |
| --- | --- |
| QEMU reports an unknown CPU property | Check `qemu-system-riscv64 --version`; do not remove Sstc from a timer lesson. 可选 Svade 不支持时去掉 `--svade`，不是去掉 Sstc。 |
| No `cortex>` prompt | Confirm `SHELL_DEMO=1` and a prepared image. 默认 Make 演示不是 Shell；直接运行 `bash scripts/quickstart.sh`。 |
| Typing seems ignored, or `quit` does not exit | Use a real TTY for the interactive launcher; host exit is **Ctrl+A, then x**. 自动环境用 `--check`；来宾 `quit` 不会退出 QEMU。 |
| GDB says connection refused or stops at unexpected addresses | Use the same `kernel.elf` with `qemu-gdb`, check loopback port 1234, and detach before console exit. 调试用同一构建；需要换端口时同时修改 `GDB_PORT` 和 `target remote`。 |
| Build options or evidence seem stuck | Use a new `BUILD` per variant; flags aren't object prerequisites. WSL 使用 Linux 文件系统，路径不要含空格或逗号；读日志里本轮 SHA 再排查。 |
| A chapter is missing or builds the wrong variant | Use a complete copy of the files for that version, such as a source ZIP. Check `python3 -m tools.course list` and the `source=` recorded in `revision.log`; do not mix the final tree and older lab flags. |
