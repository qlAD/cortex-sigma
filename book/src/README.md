# Cortex-Σ 从零到一 橙皮书

从空仓库起步，用 C 和 RISC-V 汇编在 QEMU `virt` 上实现一个能从磁盘运行用户程序的操作系统。这里是 Cortex-Σ 唯一的课程文档；[项目首页](../../README.md)提供最终版 Shell 的快速体验。

## 目录

- [怎么读这本书](#reading-paths) · [章节源码与验收索引](#chapter-index) · [历史快照与原始证据](#historical-snapshots)
- [第零篇　准备知识](#part-zero)：[计算机系统](foundations/01-computer-systems.md#prep-ch01) · [RISC-V ISA](foundations/02-riscv-isa.md#prep-ch02) · [编译链接](foundations/03-compilation-and-linking.md#prep-ch03) · [嵌入式开发](foundations/04-embedded-development.md#prep-ch04) · [汇编与调用约定](foundations/05-assembly-and-abi.md#prep-ch05)
- 第一篇　从空仓库到自研启动：[第 1 章](lessons/01-setup.md#lab-ch01) · [第 2 章](lessons/02-boot.md#lab-ch02) · [第 3 章](lessons/03-uart.md#lab-ch03)
- 第二篇　接管硬件并进入用户态：[第 4 章](lessons/04-traps.md#lab-ch04) · [第 5 章](lessons/05-sv39.md#lab-ch05) · [第 6 章](lessons/06-user-mode.md#lab-ch06)
- 第三篇　进程、线程、调度与同步：[第 7 章](lessons/07-processes.md#lab-ch07) · [第 8 章](lessons/08-threads.md#lab-ch08) · [第 9 章](lessons/09-preemption.md#lab-ch09) · [第 10 章](lessons/10-locks.md#lab-ch10)
- 第四篇　磁盘文件、换页与权限：[第 11 章](lessons/11-virtio.md#lab-ch11) · [第 12 章](lessons/12-filesystem.md#lab-ch12) · [第 13 章](lessons/13-swap.md#lab-ch13) · [第 14 章](lessons/14-file-abi.md#lab-ch14)
- 第五篇　Shell、验收与性能：[第 15 章](lessons/15-disk-elf.md#lab-ch15) · [第 16 章](lessons/16-integration.md#lab-ch16) · [第 17 章](lessons/17-benchmark.md#lab-ch17)
- 第六篇　发布与架构取舍：[第 18 章](lessons/18-release.md#lab-ch18) · [第 19 章](lessons/19-architecture.md#lab-ch19)
- [附录 A–E](appendices/a-command-reference.md#appendices)

<a id="reading-paths"></a>

## 怎么读这本书

**准备知识。** 初次接触 RISC-V 或裸机开发，可以先读[第零篇](#part-zero)。按[第 1 章](lessons/01-setup.md#lab-ch01)安装工具链。用 Linux 文件系统，不在含空格或逗号的路径下构建。

<a id="build-track"></a>

**路线一：从空仓库顺做。** 按第 1 章建立独立的学习仓库。之后每章在自己的仓库实现，先验收再进入下一章，不需要 GitHub 账号、远端分支或 PR。实验路径按你的源码根目录解释。在学习仓库用 `PYTHONPATH="$ref" python3 -m tools.course verify 05 --tree "$PWD"` 检验自己的实现；`$ref` 是本项目源码的绝对路径。

<a id="reference-patches"></a>

需要对照或补齐实现时，从自己的学习仓库运行下列命令。例子比较当前版本第 4、5 章的 `source/`、`tests/`、`benchmarks/`，不含讲义和历史证据。先自己做；只想读差异时看到 `--stat` 即可停。只有兼容的起点才能应用，不要用补丁覆盖自己的成果。

```bash
patch_file=$(mktemp)
PYTHONPATH="$ref" python3 -m tools.course patch 05 > "$patch_file" &&
  git apply --stat "$patch_file" &&
  git apply --check "$patch_file" &&
  git apply "$patch_file"
```

<a id="replay-track"></a>

**路线二：直接复跑一章。** 从项目根目录运行下面的命令（可先按[首页](../../README.md)取得源码；ZIP、浅克隆都可用）。`verify` 默认检查当前 `course/lessons/` 下的参考代码，把本轮构建和日志放在新的 `build/learn-*`。自动验收不替代 GDB、真实终端或设计作业。

```bash
python3 -m tools.course list
python3 -m tools.course verify 05
python3 -m tools.course verify --all
```

<a id="manual-replay"></a>

**手动实验与 GDB。** 如果只跳章，已完成的代码不必再写一遍。从项目根目录按下例复制当章到一次性目录（第 19 章用第 15 章目录），再到本章的手动验收节；`source/`、`build/` 和 `evidence/chNN/` 都相对于这份副本。GDB 与 QEMU 两个终端进入同一份副本，并选用同一轮的 `kernel.elf`。不要覆盖仓库自带的证据，也不要用最终版 `source/` 代替旧章。

```bash
ref=$(pwd -P)
chapter=05-sv39
number=${chapter%%-*}
mkdir -p "$ref/build" &&
  run=$(mktemp -d "$ref/build/chapter-$number-XXXXXX") &&
  cp -R "$ref/course/lessons/$chapter/." "$run/" &&
  cd "$run" && mkdir -p "evidence/ch$number" &&
  printf '本轮工作目录：%s\n' "$run"
```

<a id="chapter-index"></a>

## 章节源码与验收索引

源码链接是本版本的完成态。自动验收在项目根目录运行 `python3 -m tools.course verify NN`；手动实验从下表对应一栏进入。

| 章 | 参考代码 | 手动验收 |
| --- | --- | --- |
| [01 · 工具链与空仓库](lessons/01-setup.md#lab-ch01) | [`01-setup`](../../course/lessons/01-setup) | [本章验收](lessons/01-setup.md#verify-ch01) |
| [02 · 没有固件的启动](lessons/02-boot.md#lab-ch02) | [`02-boot`](../../course/lessons/02-boot) | [本章验收](lessons/02-boot.md#verify-ch02) |
| [03 · 串口、断言与 GDB](lessons/03-uart.md#lab-ch03) | [`03-uart`](../../course/lessons/03-uart) | [本章验收](lessons/03-uart.md#verify-ch03) |
| [04 · 陷阱与时钟](lessons/04-traps.md#lab-ch04) | [`04-traps`](../../course/lessons/04-traps) | [本章验收](lessons/04-traps.md#verify-ch04) |
| [05 · 物理页与 Sv39](lessons/05-sv39.md#lab-ch05) | [`05-sv39`](../../course/lessons/05-sv39) | [本章验收](lessons/05-sv39.md#verify-ch05) |
| [06 · 第一个用户程序](lessons/06-user-mode.md#lab-ch06) | [`06-user-mode`](../../course/lessons/06-user-mode) | [本章验收](lessons/06-user-mode.md#verify-ch06) |
| [07 · 进程与独立地址空间](lessons/07-processes.md#lab-ch07) | [`07-processes`](../../course/lessons/07-processes) | [本章验收](lessons/07-processes.md#verify-ch07) |
| [08 · 共享地址空间与线程](lessons/08-threads.md#lab-ch08) | [`08-threads`](../../course/lessons/08-threads) | [本章验收](lessons/08-threads.md#verify-ch08) |
| [09 · 时钟抢占与多 hart](lessons/09-preemption.md#lab-ch09) | [`09-preemption`](../../course/lessons/09-preemption) | [本章验收](lessons/09-preemption.md#verify-ch09) |
| [10 · 原子操作、自旋锁与互斥锁](lessons/10-locks.md#lab-ch10) | [`10-locks`](../../course/lessons/10-locks) | [本章验收](lessons/10-locks.md#verify-ch10) |
| [11 · Virtio 块设备与交换槽](lessons/11-virtio.md#lab-ch11) | [`11-virtio`](../../course/lessons/11-virtio) | [本章验收](lessons/11-virtio.md#verify-ch11) |
| [12 · CortexFS 与重启持久化](lessons/12-filesystem.md#lab-ch12) | [`12-filesystem`](../../course/lessons/12-filesystem) | [本章验收](lessons/12-filesystem.md#verify-ch12) |
| [13 · 按需分页与真实换页](lessons/13-swap.md#lab-ch13) | [`13-swap`](../../course/lessons/13-swap) | [本章验收](lessons/13-swap.md#verify-ch13) |
| [14 · 用户文件 ABI](lessons/14-file-abi.md#lab-ch14) | [`14-file-abi`](../../course/lessons/14-file-abi) | [本章验收](lessons/14-file-abi.md#verify-ch14) |
| [15 · Shell 与磁盘 ELF](lessons/15-disk-elf.md#lab-ch15) | [`15-disk-elf`](../../course/lessons/15-disk-elf) | [本章验收](lessons/15-disk-elf.md#verify-ch15) |
| [16 · 综合验收与证据](lessons/16-integration.md#lab-ch16) | [`16-integration`](../../course/lessons/16-integration) | [本章验收](lessons/16-integration.md#verify-ch16) |
| [17 · 两种驻留预算的分页基准](lessons/17-benchmark.md#lab-ch17) | [`17-benchmark`](../../course/lessons/17-benchmark) | [本章验收](lessons/17-benchmark.md#verify-ch17) |
| [18 · 发布与热修演练](lessons/18-release.md#lab-ch18) | [发布演练脚本](../../scripts/release-practice.sh) | [本章验收](lessons/18-release.md#verify-ch18) |
| [19 · 三种内核设计对照](lessons/19-architecture.md#lab-ch19) | [复用第 15 章](../../course/lessons/15-disk-elf) | [本章验收](lessons/19-architecture.md#verify-ch19) |

<a id="historical-snapshots"></a>

## 历史快照与原始证据

这些 SHA 只用于核对曾经取证的代码，不是当前课程的下载或验收入口。归档日志不代表当前参考代码通过验收，也不要使用日志里的旧机器绝对路径。

<details>
<summary>查看原始提交和归档证据</summary>

| 章 | 起点 | 结束快照 | 验收入口（含命令） | 归档证据 |
| --- | --- | --- | --- | --- |
| 01 仓库与工具链 | 空仓库；初始化基线 `6ab418c` | `d926846` | [§1.6](lessons/01-setup.md#verify-ch01)：工具版本、分支和文档 | [`ch01`](../../evidence/ch01) |
| 02 自研启动 | `d926846` | `13eb921` | [§2.5](lessons/02-boot.md#verify-ch02)：构建 ELF，QEMU 监视器读启动标记 | [`ch02`](../../evidence/ch02) |
| 03 串口、断言与 GDB | `13eb921` | `d725475` | [§3.4–3.5](lessons/03-uart.md#verify-ch03)：正常启动、独立断言镜像和 GDB | [`ch03`](../../evidence/ch03) |
| 04 陷阱与时钟 | `d725475` | `2fa5476` | [§4.6](lessons/04-traps.md#verify-ch04)：S 态 `ecall` 与三次时钟中断 | [`ch04`](../../evidence/ch04) |
| 05 物理页与 Sv39 | `2fa5476` | `b4b6292` | [§5.5](lessons/05-sv39.md#verify-ch05)：映射、清零和零地址缺页 | [`ch05`](../../evidence/ch05) |
| 06 首个 U 态程序 | `b4b6292` | `ea5891c` | [§6.5](lessons/06-user-mode.md#verify-ch06)：用户 ELF 与 ABI v0；跳章从验收命令开始 | [`ch06`](../../evidence/ch06) |
| 07 进程与地址空间 | `ea5891c` | `3798361` | [§7.6](lessons/07-processes.md#verify-ch07)：交替运行、不同 `satp`、相同栈 VA | [`ch07`](../../evidence/ch07) |
| 08 共享地址空间线程 | `3798361` | `1ccc007` | [§8.5](lessons/08-threads.md#verify-ch08)：共享 `satp`、独立栈与末次释放 | [`ch08`](../../evidence/ch08) |
| 09 抢占与三核 | `1ccc007` | `7a157aa` | [§9.6](lessons/09-preemption.md#verify-ch09)：单核对照、三核上线、时钟抢占 | [`ch09`](../../evidence/ch09) |
| 10 同步与互斥 | `7a157aa` | `4141a7e` | [§10.6](lessons/10-locks.md#verify-ch10)：双计数、阻塞与移交 | [`ch10`](../../evidence/ch10) |
| 11 磁盘与交换槽 | `4141a7e` | `5da84dc` | [§11.5–11.6](lessons/11-virtio.md#verify-ch11)：`tests/ch11_disk.py` 与 GDB | [`ch11`](../../evidence/ch11) |
| 12 CortexFS | `5da84dc` | `56fa5fd` | [§12.5–12.6](lessons/12-filesystem.md#verify-ch12)：双启动、`tests/ch12_fs.py` 与 GDB | [`ch12`](../../evidence/ch12) |
| 13 分页与置换 | `56fa5fd` | `f9b9b26` | [§13.6–13.7](lessons/13-swap.md#verify-ch13)：`tests/ch13_paging.py` 与 GDB | [`ch13`](../../evidence/ch13) |
| 14 文件 ABI | `f9b9b26` | `6181341` | [§14.5–14.6](lessons/14-file-abi.md#verify-ch14)：`tests/ch14_files.py` 与 GDB | [`ch14`](../../evidence/ch14) |
| 15 Shell 与磁盘 ELF | `6181341` | `8fce588` | [§15.6](lessons/15-disk-elf.md#verify-ch15)：`tests/ch15_shell.py`，跳章从构建应用和镜像开始 | [`ch15`](../../evidence/ch15) |
| 16 综合演示 | `8fce588` | `d4067bd` | [§16.2–16.4](lessons/16-integration.md#verify-ch16)：五组宿主回归，再补 GDB 和交互记录 | [`ch16/run01`](../../evidence/ch16/run01) |
| 17 分页基准 | `d4067bd` | `d0c5df1` | [§17.4](lessons/17-benchmark.md#verify-ch17)：先复跑正确性门槛，再测两组驻留预算 | [`ch17`](../../evidence/ch17) |
| 18 发布练习 | 假设由已验收的 `develop` 切出 | 示例；无本章发布快照 | [离线验收](lessons/18-release.md#verify-ch18)：检查合并点、标签与修正回合 | 不把示例当作发布记录 |
| 19 架构对照 | `8fce588` 的 Shell 实现 | 同一快照；无代码改动 | [§19.4](lessons/19-architecture.md#verify-ch19)：沿第 15 章负载核对路径与取舍 | `ch15`、`ch16/run01`；无跨架构基准 |

</details>

<a id="part-zero"></a>

# 第零篇　准备知识

假设我们写了一个加法程序。它先收到两个数 **2 和 3**，再从内存读出一个数 **4**，最后算出 **9**。人一眼就能算出答案。计算机需要有人告诉它，去哪里取数，用哪条指令相加，算完把答案放在哪里。

这一篇就跟着这三个数走。先用纸笔模拟一台只会几条指令的小机器，再看 RISC-V 怎么表达同样的动作。到 0.4，你会让这个程序在 QEMU 里跑起来，并在 GDB 里亲眼看到结果 **9**。0.5 再回头解释，为什么传进去的是两个数，拿回来的却只需要看一个寄存器。

第一次读，先顺着正文走。看到 `0x`、`ELF`、`ABI` 时，可以等读到对应的例子再回头看。没有装过相关工具也可以读完前两节。要亲手运行第三、四节时，按[第 1 章](lessons/01-setup.md#lab-ch01)装好工具，然后回到这里。

本篇按 PLCT Lab 的 `riscv-operating-system-mooc` 五份课件编排。课件里的汇编以 RV32I 为主，这里的动手示例用 Cortex-Σ 的 RV64 环境。原课件与页码见[篇末索引](foundations/05-assembly-and-abi.md#prep-slide-index)。

