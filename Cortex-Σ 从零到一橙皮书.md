# Cortex-Σ 从零到一 橙皮书

从空仓库起步，用 C 和 RISC-V 汇编在 QEMU `virt` 上实现一个能从磁盘运行用户程序的操作系统。这里是 Cortex-Σ 唯一的课程文档；[项目首页](README.md)提供最终版 Shell 的快速体验。

## 目录

- [怎么读这本书](#reading-paths) · [章节源码与验收索引](#chapter-index) · [历史快照与原始证据](#historical-snapshots)
- [第零篇　准备知识](#part-zero)：[计算机系统](#prep-ch01) · [RISC-V ISA](#prep-ch02) · [编译链接](#prep-ch03) · [嵌入式开发](#prep-ch04) · [汇编与调用约定](#prep-ch05)
- 第一篇　从空仓库到自研启动：[第 1 章](#lab-ch01) · [第 2 章](#lab-ch02) · [第 3 章](#lab-ch03)
- 第二篇　接管硬件并进入用户态：[第 4 章](#lab-ch04) · [第 5 章](#lab-ch05) · [第 6 章](#lab-ch06)
- 第三篇　进程、线程、调度与同步：[第 7 章](#lab-ch07) · [第 8 章](#lab-ch08) · [第 9 章](#lab-ch09) · [第 10 章](#lab-ch10)
- 第四篇　磁盘文件、换页与权限：[第 11 章](#lab-ch11) · [第 12 章](#lab-ch12) · [第 13 章](#lab-ch13) · [第 14 章](#lab-ch14)
- 第五篇　Shell、验收与性能：[第 15 章](#lab-ch15) · [第 16 章](#lab-ch16) · [第 17 章](#lab-ch17)
- 第六篇　发布与架构取舍：[第 18 章](#lab-ch18) · [第 19 章](#lab-ch19)
- [附录 A–E](#appendices)

<a id="reading-paths"></a>

## 怎么读这本书

**准备知识。** 初次接触 RISC-V 或裸机开发，可以先读[第零篇](#part-zero)。按[第 1 章](#lab-ch01)安装工具链。用 Linux 文件系统，不在含空格或逗号的路径下构建。

<a id="build-track"></a>

**路线一：从空仓库顺做。** 按第 1 章建立独立的学习仓库。之后每章在自己的仓库实现，先验收再进入下一章，不需要 GitHub 账号、远端分支或 PR。实验路径按你的源码根目录解释。在学习仓库用 `python3 "$ref/scripts/learn.py" verify 05 --tree "$PWD"` 检验自己的实现；`$ref` 是本项目源码的绝对路径。

<a id="reference-patches"></a>

需要对照或补齐实现时，从自己的学习仓库运行下列命令。例子比较当前版本第 4、5 章的 `source/`、`tests/`、`benchmarks/`，不含讲义和历史证据。先自己做；只想读差异时看到 `--stat` 即可停。只有兼容的起点才能应用，不要用补丁覆盖自己的成果。

```bash
patch_file=$(mktemp)
python3 "$ref/scripts/learn.py" patch 05 > "$patch_file" &&
  git apply --stat "$patch_file" &&
  git apply --check "$patch_file" &&
  git apply "$patch_file"
```

<a id="replay-track"></a>

**路线二：直接复跑一章。** 从项目根目录运行下面的命令（可先按[首页](README.md)取得源码；ZIP、浅克隆都可用）。`verify` 默认检查当前 `learn/` 下的参考代码，把本轮构建和日志放在新的 `build/learn-*`。自动验收不替代 GDB、真实终端或设计作业。

```bash
python3 scripts/learn.py list
python3 scripts/learn.py verify 05
python3 scripts/learn.py verify --all
```

<a id="manual-replay"></a>

**手动实验与 GDB。** 如果只跳章，已完成的代码不必再写一遍。从项目根目录按下例复制当章到一次性目录（第 19 章用第 15 章目录），再到本章的手动验收节；`source/`、`build/` 和 `evidence/chNN/` 都相对于这份副本。GDB 与 QEMU 两个终端进入同一份副本，并选用同一轮的 `kernel.elf`。不要覆盖仓库自带的证据，也不要用最终版 `source/` 代替旧章。

```bash
ref=$(pwd -P)
chapter=05-sv39
number=${chapter%%-*}
mkdir -p "$ref/build" &&
  run=$(mktemp -d "$ref/build/chapter-$number-XXXXXX") &&
  cp -R "$ref/learn/$chapter/." "$run/" &&
  cd "$run" && mkdir -p "evidence/ch$number" &&
  printf '本轮工作目录：%s\n' "$run"
```

<a id="chapter-index"></a>

## 章节源码与验收索引

源码链接是本版本的完成态。自动验收在项目根目录运行 `python3 scripts/learn.py verify NN`；手动实验从下表对应一栏进入。

| 章 | 参考代码 | 手动验收 |
| --- | --- | --- |
| [01 · 工具链与空仓库](#lab-ch01) | [`01-setup`](learn/01-setup/) | [本章验收](#verify-ch01) |
| [02 · 没有固件的启动](#lab-ch02) | [`02-boot`](learn/02-boot/) | [本章验收](#verify-ch02) |
| [03 · 串口、断言与 GDB](#lab-ch03) | [`03-uart`](learn/03-uart/) | [本章验收](#verify-ch03) |
| [04 · 陷阱与时钟](#lab-ch04) | [`04-traps`](learn/04-traps/) | [本章验收](#verify-ch04) |
| [05 · 物理页与 Sv39](#lab-ch05) | [`05-sv39`](learn/05-sv39/) | [本章验收](#verify-ch05) |
| [06 · 第一个用户程序](#lab-ch06) | [`06-user-mode`](learn/06-user-mode/) | [本章验收](#verify-ch06) |
| [07 · 进程与独立地址空间](#lab-ch07) | [`07-processes`](learn/07-processes/) | [本章验收](#verify-ch07) |
| [08 · 共享地址空间与线程](#lab-ch08) | [`08-threads`](learn/08-threads/) | [本章验收](#verify-ch08) |
| [09 · 时钟抢占与多 hart](#lab-ch09) | [`09-preemption`](learn/09-preemption/) | [本章验收](#verify-ch09) |
| [10 · 原子操作、自旋锁与互斥锁](#lab-ch10) | [`10-locks`](learn/10-locks/) | [本章验收](#verify-ch10) |
| [11 · Virtio 块设备与交换槽](#lab-ch11) | [`11-virtio`](learn/11-virtio/) | [本章验收](#verify-ch11) |
| [12 · CortexFS 与重启持久化](#lab-ch12) | [`12-filesystem`](learn/12-filesystem/) | [本章验收](#verify-ch12) |
| [13 · 按需分页与真实换页](#lab-ch13) | [`13-swap`](learn/13-swap/) | [本章验收](#verify-ch13) |
| [14 · 用户文件 ABI](#lab-ch14) | [`14-file-abi`](learn/14-file-abi/) | [本章验收](#verify-ch14) |
| [15 · Shell 与磁盘 ELF](#lab-ch15) | [`15-disk-elf`](learn/15-disk-elf/) | [本章验收](#verify-ch15) |
| [16 · 综合验收与证据](#lab-ch16) | [`16-integration`](learn/16-integration/) | [本章验收](#verify-ch16) |
| [17 · 两种驻留预算的分页基准](#lab-ch17) | [`17-benchmark`](learn/17-benchmark/) | [本章验收](#verify-ch17) |
| [18 · 发布与热修演练](#lab-ch18) | [发布演练脚本](scripts/release-practice.sh) | [本章验收](#verify-ch18) |
| [19 · 三种内核设计对照](#lab-ch19) | [复用第 15 章](learn/15-disk-elf/) | [本章验收](#verify-ch19) |

<a id="historical-snapshots"></a>

## 历史快照与原始证据

这些 SHA 只用于核对曾经取证的代码，不是当前课程的下载或验收入口。归档日志不代表当前参考代码通过验收，也不要使用日志里的旧机器绝对路径。

<details>
<summary>查看原始提交和归档证据</summary>

| 章 | 起点 | 结束快照 | 验收入口（含命令） | 归档证据 |
| --- | --- | --- | --- | --- |
| 01 仓库与工具链 | 空仓库；初始化基线 `6ab418c` | `d926846` | [§1.6](#verify-ch01)：工具版本、分支和文档 | [`ch01`](evidence/ch01/) |
| 02 自研启动 | `d926846` | `13eb921` | [§2.5](#verify-ch02)：构建 ELF，QEMU 监视器读启动标记 | [`ch02`](evidence/ch02/) |
| 03 串口、断言与 GDB | `13eb921` | `d725475` | [§3.4–3.5](#verify-ch03)：正常启动、独立断言镜像和 GDB | [`ch03`](evidence/ch03/) |
| 04 陷阱与时钟 | `d725475` | `2fa5476` | [§4.6](#verify-ch04)：S 态 `ecall` 与三次时钟中断 | [`ch04`](evidence/ch04/) |
| 05 物理页与 Sv39 | `2fa5476` | `b4b6292` | [§5.5](#verify-ch05)：映射、清零和零地址缺页 | [`ch05`](evidence/ch05/) |
| 06 首个 U 态程序 | `b4b6292` | `ea5891c` | [§6.5](#verify-ch06)：用户 ELF 与 ABI v0；跳章从验收命令开始 | [`ch06`](evidence/ch06/) |
| 07 进程与地址空间 | `ea5891c` | `3798361` | [§7.6](#verify-ch07)：交替运行、不同 `satp`、相同栈 VA | [`ch07`](evidence/ch07/) |
| 08 共享地址空间线程 | `3798361` | `1ccc007` | [§8.5](#verify-ch08)：共享 `satp`、独立栈与末次释放 | [`ch08`](evidence/ch08/) |
| 09 抢占与三核 | `1ccc007` | `7a157aa` | [§9.6](#verify-ch09)：单核对照、三核上线、时钟抢占 | [`ch09`](evidence/ch09/) |
| 10 同步与互斥 | `7a157aa` | `4141a7e` | [§10.6](#verify-ch10)：双计数、阻塞与移交 | [`ch10`](evidence/ch10/) |
| 11 磁盘与交换槽 | `4141a7e` | `5da84dc` | [§11.5–11.6](#verify-ch11)：`tests/ch11_disk.py` 与 GDB | [`ch11`](evidence/ch11/) |
| 12 CortexFS | `5da84dc` | `56fa5fd` | [§12.5–12.6](#verify-ch12)：双启动、`tests/ch12_fs.py` 与 GDB | [`ch12`](evidence/ch12/) |
| 13 分页与置换 | `56fa5fd` | `f9b9b26` | [§13.6–13.7](#verify-ch13)：`tests/ch13_paging.py` 与 GDB | [`ch13`](evidence/ch13/) |
| 14 文件 ABI | `f9b9b26` | `6181341` | [§14.5–14.6](#verify-ch14)：`tests/ch14_files.py` 与 GDB | [`ch14`](evidence/ch14/) |
| 15 Shell 与磁盘 ELF | `6181341` | `8fce588` | [§15.6](#verify-ch15)：`tests/ch15_shell.py`，跳章从构建应用和镜像开始 | [`ch15`](evidence/ch15/) |
| 16 综合演示 | `8fce588` | `d4067bd` | [§16.2–16.4](#verify-ch16)：五组宿主回归，再补 GDB 和交互记录 | [`ch16/run01`](evidence/ch16/run01/) |
| 17 分页基准 | `d4067bd` | `d0c5df1` | [§17.4](#verify-ch17)：先复跑正确性门槛，再测两组驻留预算 | [`ch17`](evidence/ch17/) |
| 18 发布练习 | 假设由已验收的 `develop` 切出 | 示例；无本章发布快照 | [离线验收](#verify-ch18)：检查合并点、标签与修正回合 | 不把示例当作发布记录 |
| 19 架构对照 | `8fce588` 的 Shell 实现 | 同一快照；无代码改动 | [§19.4](#verify-ch19)：沿第 15 章负载核对路径与取舍 | `ch15`、`ch16/run01`；无跨架构基准 |

</details>

<a id="part-zero"></a>

# 第零篇　准备知识

假设我们写了一个加法程序。它先收到两个数 **2 和 3**，再从内存读出一个数 **4**，最后算出 **9**。人一眼就能算出答案。计算机需要有人告诉它，去哪里取数，用哪条指令相加，算完把答案放在哪里。

这一篇就跟着这三个数走。先用纸笔模拟一台只会几条指令的小机器，再看 RISC-V 怎么表达同样的动作。到 0.4，你会让这个程序在 QEMU 里跑起来，并在 GDB 里亲眼看到结果 **9**。0.5 再回头解释，为什么传进去的是两个数，拿回来的却只需要看一个寄存器。

第一次读，先顺着正文走。看到 `0x`、`ELF`、`ABI` 时，可以等读到对应的例子再回头看。没有装过相关工具也可以读完前两节。要亲手运行第三、四节时，按[第 1 章](#lab-ch01)装好工具，然后回到这里。

本篇按 PLCT Lab 的 `riscv-operating-system-mooc` 五份课件编排。课件里的汇编以 RV32I 为主，这里的动手示例用 Cortex-Σ 的 RV64 环境。原课件与页码见[篇末索引](#prep-slide-index)。

<a id="prep-ch01"></a>

## 0.1　计算机系统概述

### 硬件如何执行程序

纸上写着 `2 + 3`，你可以直接心算。处理器做同样的事时，要先把 **2** 和 **3** 放进它能直接操作的位置。这些位置叫**寄存器**。可以把一个寄存器想成处理器手边的一格草稿纸，格子不多，用来放眼下正在用的数。

**内存**能放更多东西，每个字节都有编号。这个编号叫**地址**。内存既能放数字，也能放指令。处理器怎么知道现在要读哪条指令？它有一个专门记指令地址的位置，叫**程序计数器（PC）**。当 PC 是 8 时，处理器去地址 8 找当前指令。指令如果说「到地址 3 取数」，处理器接下来才访问地址 3。

| 组成 | 负责什么 | 调试时怎样观察 |
| --- | --- | --- |
| PC（程序计数器） | 指出当前要执行的指令地址 | 在 GDB 中读 `$pc`，再反汇编该地址 |
| 通用寄存器 | 保存计算用的整数、指针和临时结果 | 用 `info registers` 看寄存器内容 |
| 主存 | 按地址保存程序字节和数据 | 用 GDB 的 `x` 命令查看指定地址 |
| 外设 | 提供终端、计时器、磁盘等功能 | 操作系统通过平台定义的设备接口访问 |

这就是课件介绍的**存储程序**思想。把另一串指令放进内存，硬件还是照原来的顺序取指和执行，跑出来的就可以是另一个程序。这个模型常与冯·诺依曼架构一起介绍。

假设地址 8 放着「把地址 3 的数读到 R0」。处理器执行这一步时，先根据 PC 去地址 8 取出指令，这叫**取指**。然后识别出这是一条读内存的指令，这叫**译码**。最后它去地址 3 读数，把值放进 R0，这叫**执行**。在接下来的八位机例子里，每条指令占一字节，正常执行后 PC 从 8 移到 9。以后遇到跳转，PC 也可以直接变成别的地址。

### 手推一个八位教学机

沿用课件的教学机模型，内存地址 3、4 分别存放 2 和 5，地址 5 用来收结果，程序放在其他地址。按课件的低位 opcode 设计，下面四条指令里的地址占四位。

| 指令动作 | 八位编码 | 执行效果 |
| --- | --- | --- |
| 从地址 3 读到 R0 | `0011 00 01` | R0 = 2 |
| 从地址 4 读到 R1 | `0100 01 01` | R1 = 5 |
| R0 与 R1 相加，结果写回 R0 | `00 01 00 11` | R0 = 7，最高两位在这条指令中取 0 |
| 把 R0 写到地址 5 | `0101 00 10` | 内存地址 5 的字节变为 7 |

汇编用助记符和标号表达这些操作，C 则让编译器把表达式、循环和函数转成目标 ISA 的指令。运行 `printf` 还涉及库函数、输出缓冲及操作系统提供的 I/O 服务。库调用有时只在用户态完成，例如数据先写入缓冲区时。

现在给四条指令分配地址，把它们依次放在地址 8–11。数据仍放在地址 3–5。假设初始 PC 为 8，R0、R1 和地址 5 都为 0。逐条执行时，观察点设在每条指令完成之后。

| 刚执行的 PC | 下一 PC | R0 | R1 | 内存地址 5 | 发生了什么 |
| --- | --- | --- | --- | --- | --- |
| 8 | 9 | 2 | 0 | 0 | 指令存放在地址 8，操作数来自地址 3 |
| 9 | 10 | 2 | 5 | 0 | 第二次读内存，仅改变 R1 |
| 10 | 11 | 7 | 5 | 0 | 加法仅写回 R0 |
| 11 | 12 | 7 | 5 | 7 | STORE 才更新结果所在的内存 |

以第一条指令为例，PC 指向 8，处理器取出 `0011 00 01`。最低两位 `01` 说明操作是 LOAD，中间两位 `00` 选 R0，高四位 `0011` 给出数据地址 3。**地址 8 决定到哪里找指令，地址 3 决定 LOAD 到哪里找数据。** 第四条完成时练习就停止手推，这个例子没有定义停机指令。

### 存储层次与操作系统接口

试着想一想，刚才 R0 里的 7、地址 5 里的 7，以及保存到磁盘文件里的 7，为什么要放在不同地方。

- **寄存器**给处理器当前的指令直接使用，容量小。
- **缓存**暂时保留处理器刚用过的数据和附近的数据，方便很快再取。
- **主存**放正在运行的程序和数据，断电后通常就丢失。
- **磁盘等持久存储**用来保留文件，关机后还能读回来。

应用如果要读磁盘文件，可以把「请打开这个文件」的请求交给操作系统。操作系统查权限、找文件，再通过驱动与设备打交道。程序请求操作系统服务的入口叫**系统调用**。后面[第 5 章](#lab-ch05)会用页表管理内存访问，[第 6 章](#lab-ch06)会让程序用 `ecall` 请求内核服务。

**自查。** 如果删掉最后一条 STORE，R0 仍等于 7，地址 5 则保持原值。这个差异对应寄存器写回和内存写入两类副作用。

自查再进一步。依次访问数组的第 0、1、2 个元素，主要体现**空间局部性**，因为它们的地址相邻。循环的计数变量若反复访问同一个存储位置，主要体现**时间局部性**。观察输出时也可以区分层次。应用调用 `printf` 后，库负责把整数格式化成字符，缓冲区需要输出时再请求操作系统，最后由内核与驱动推进实际 I/O。

<a id="prep-ch02"></a>

## 0.2　RISC-V 指令集架构

### ISA 与实现

刚才的八位机把指令最后两位是 `01` 解释为「从内存读数」。换一台机器，它也许会把相同的位解释成另一种操作。要让程序能在一类机器上运行，写程序的人和造处理器的人得先约好这些位代表什么。

这份约定叫**指令集架构（ISA）**。它规定有哪些指令和寄存器、指令怎样编码、程序出错时硬件怎样报告。RISC-V 就是一套这样的约定。两颗 RISC-V 处理器的内部可以设计得很不一样，只要它们支持程序用到的那部分指令，程序就能按这部分约定执行。x86 通常归入 CISC，Arm 和 RISC-V 通常归入 RISC。初学时先记住，本书要写给 RISC-V 处理器看的指令。

怎么看 `RV64I`？先看 **64**，它说的是整数寄存器有 64 位。再看 **I**，它说这台机器支持基本的整数指令。想要硬件整数乘除，可以再选 **M** 扩展。可以把下面的表当成一张机器能力清单。RISC-V 的规范是公开的，不同团队可以据此设计自己的处理器。

| 名称 | 如何读 |
| --- | --- |
| `RV32I` | 32 位基本整数 ISA |
| `RV32IMA` | 在 RV32I 上增加整数乘除 `M` 和原子指令 `A` |
| `RV64GC` | 64 位，`G` 是 `IMAFD_Zicsr_Zifencei` 的缩写，`C` 提供压缩指令 |

编译器的 `-march` 控制可用指令，`-mabi` 控制数据模型与调用约定。比如 `rv64i` 搭配整数 ABI `lp64`。指令宽度和寄存器宽度也分属不同概念，RV64I 的基本指令仍为 32 位编码。

以 `add a0, a0, a1` 为例，ISA 规定指令把两个整数寄存器相加并写回 `a0`，结果按寄存器宽度截断。一个简单核和一个具有复杂流水线的核可以用不同办法完成这件事。ABI 再往上约定函数调用时 `a0`、`a1` 分别用来放第一个和第二个整数参数。把两种约定分清，就能理解汇编手册为什么写 `x10/x11`，而函数示例里习惯写 `a0/a1`。

再用一个问题区分 `-march` 和 `-mabi`。如果用 `-march=rv64im`，编译器可以为整数乘法生成 `mul`。目标机若只实现 RV64I，运行到该指令会遇到非法指令异常。即使两份代码使用同一个 `-march`，互相调用时也仍需遵守兼容的 ABI，比如对参数放在哪些寄存器上达成一致。

### Hart、特权和陷阱

假设两条指令流同时执行。一条已经跑到地址 100，另一条还在地址 20，它们分别要有自己的 PC 和寄存器。RISC-V 把这样一个能独立执行指令流的硬件线程叫 **hart**。几个 hart 可以使用同一片内存，所以后面[第 9 章](#lab-ch09)才需要协调它们。本节先只跟着一个 hart 走。它有 32 个整数寄存器 `x0–x31`（以 RV32I/RV64I 为例），其中 `x0` 读出来永远是 0。

再想一个问题。如果每个应用都能直接改内核的地址设置，一个程序写错地址就可能影响其他程序。RISC-V 用**特权级**区分机器此刻允许做什么。M 态权限最高，平台固件可以在这里配置机器。Cortex-Σ 的内核主要在 S 态运行，普通应用在限制更多的 U 态运行。

应用遇到需要内核处理的事时，处理器会暂时转去执行一段专门的处理代码，这次控制流转移叫**陷阱**。先问三个问题。刚才执行到哪儿？为什么要转走？接下来到哪儿处理？在 S 态，这三个问题分别可以从 `sepc`、`scause` 和 `stvec` 找答案。这样的控制和状态寄存器统称 **CSR**。后面的 `satp` 也是 CSR，它告诉硬件怎样选页表和地址翻译模式。

当硬件实现物理内存保护（PMP）时，M 态可用它设置物理地址范围的读、写、执行权限。虚拟内存通过页表将虚拟地址映射到物理地址并检查权限，课件列举了 Sv32、Sv39、Sv48，本书使用 Sv39。同步异常来自当前指令，例如 `ecall` 或缺页；定时器、外部设备和软件中断则可异步改变控制流。两者都可触发陷阱，交给对应特权级的处理程序。

**自查。** U 态执行 `ecall` 属于同步异常，时钟到期属于中断。结合[第 4 章](#lab-ch04)观察入口如何读取原因。

可以把后面内核实验里的特权转换按时间顺序读。以 U 态 `ecall` 被委托给 S 态为例。

1. 用户程序按本书的系统调用约定摆好寄存器，再执行 `ecall`。
2. 硬件把触发异常的指令地址记录到 `sepc`，把原因写到 `scause`，跳到 `stvec` 配置的入口。
3. 软件入口保存需要保护的寄存器，内核判断原因、处理请求并准备返回值。
4. 对已经处理完毕的 `ecall`，内核把保存的 PC 越过这条 4 字节指令，再用 `sret` 返回。若处理程序修好了一个可重试的缺页，通常会回到原指令重试。

两个 hart 可以先后访问同一个物理地址，各自的 PC、寄存器和陷阱现场仍独立。读[第 9 章](#lab-ch09)时，可以先问当前看到的是哪个 hart 的寄存器，再问它们在共享内存里协作访问什么数据。

<a id="prep-ch03"></a>

## 0.3　编译、汇编与链接

### 从源文件到目标文件

如果把写着 `return a + b + bias;` 的文本直接放进内存，处理器不会替我们读懂 C。我们平常敲的 `gcc` 会安排几道工序，把它变成机器能执行的指令。

1. **预处理。** 先处理 `#include` 和宏，整理出接下来要编译的 C 文本。用 `-E` 可以在这里停下来。
2. **编译。** 把 C 的运算和控制结构翻译成汇编。用 `-S` 可以看到汇编文本。
3. **汇编。** 把 `add` 等汇编指令编码成机器指令，得到 `.o` 目标文件。用 `-c` 可以先做出目标文件。
4. **链接。** 把几个目标文件接起来。比如 `add.o` 只知道「我需要一个叫 `bias` 的变量」，链接器会去另一个目标文件里找它，再修补指令里与这个变量位置有关的部分。这一步修补叫**重定位**。

读实验时先只记住这条顺序。遇到文件扩展名再回来看，`.s` 直接送去汇编，`.S` 先走预处理，`.a` 是装目标文件的静态归档，`.so` 是共享对象。

跟踪实验里的名字 `bias`，可以看到四个阶段分别知道什么。

| 阶段 | 生成结果 | 此时怎样处理 `bias` |
| --- | --- | --- |
| 预处理 | `add.i` | 保留 `extern long bias;` 声明，展开宏和头文件时会修改对应源码文本 |
| 编译 | `add.s` | 选出访存和加法指令，用符号表达要访问的对象 |
| 汇编 | `add.o` | 把指令编码成机器码，并留下符号和重定位记录 |
| 链接 | `prep.elf` | 从另一个目标文件找到 `bias` 的定义，确定位置并应用重定位 |

如果另一个目标文件漏进链接命令，汇编阶段仍可成功，最后会在链接阶段报未定义引用。若符号已经有定义，重定位还可能受寻址范围约束。0.4 节使用的 `-mcmodel=medany` 就与链接后的地址有关。

### ELF 的链接视图与加载视图

装好机器码后，还需要告诉加载程序「从哪儿开始执行」「文件里的这块数据要放到内存哪里」。**ELF** 是一种文件格式，可以把这些说明和代码、数据装在同一个文件里。前一步的 `.o` 也常用 ELF 格式，不过它还在等链接。链接后的实验文件 `prep.elf` 有确定的入口地址。

读 ELF 时先问自己在做什么。如果你在查某个函数或变量，就找**节**和符号表。如果你在研究程序怎么装入内存，就找**程序头**描述的段。可以把它们理解成同一个文件的两份目录，一份按链接器关心的内容分组，一份说明加载器该搬哪些范围。

| 观察对象 | 看什么 | 命令 |
| --- | --- | --- |
| ELF 文件头 | 类别、字节序、机器类型、文件类型和入口 | `readelf -h` |
| 节头与节 | `.text`、`.rodata`、`.data`、`.bss`，以及符号、重定位等元数据 | `readelf -S`、`readelf -s`、`readelf -r` |
| 程序头与段 | 加载地址、长度、对齐和权限；`PT_LOAD` 给出装载范围 | `readelf -l` |

节用于组织链接输入和输出，一个可加载段可覆盖多个节。加载器按程序头处理映射，当可加载段的内存长度大于文件长度时，清零超出的部分，常用于容纳 `.bss`。链接器脚本可以指定入口、节布局和地址。读[第 2 章](#lab-ch02)时可对照 [source/linker.ld](source/linker.ld)，读[第 15 章](#lab-ch15)时可跟踪内核怎样按 ELF 程序头加载用户程序。

Binutils 包含汇编器 `as`、链接器 `ld`、归档工具 `ar`、格式转换工具 `objcopy`、反汇编工具 `objdump` 和 ELF 检查工具 `readelf`。反汇编可用来核对编译器如何处理分支和函数调用；`readelf -r` 适合找出链接前仍待修补的引用。

把文件视图和内存视图对照起来。假设某个 `PT_LOAD` 给出文件偏移 `0x2000`、虚拟地址 `0x80002000`、文件长度 `0x20` 字节和内存长度 `0x1020` 字节。在按该虚拟地址加载的模型里，先把头 32 字节装入 `0x80002000–0x8000201f`，再把 `0x80002020–0x8000301f` 的 4096 字节清零。后面这块可容纳未初始化数据，所以 ELF 可以为它留出内存而节省磁盘空间。这个数字例子用来练习读表，实际地址和长度以工具输出为准。

### 动手看四个阶段

在 WSL 的 Bash 运行。实验目录由 `mktemp` 创建，后面两节沿用同一目录。

```bash
prep_dir=$(mktemp -d)
cd "$prep_dir"
cat > add.c <<'EOF'
extern long bias;

long add_bias(long a, long b)
{
    return a + b + bias;
}
EOF
riscv64-linux-gnu-gcc -march=rv64i -mabi=lp64 -E add.c -o add.i
riscv64-linux-gnu-gcc -march=rv64i -mabi=lp64 -mcmodel=medany -ffreestanding -fno-pic \
  -O2 -g -S add.i -o add.s
riscv64-linux-gnu-gcc -march=rv64i -mabi=lp64 -c add.s -o add.o
riscv64-linux-gnu-readelf -h -s -r add.o
riscv64-linux-gnu-objdump -dr add.o
```

**自查。** `add.o` 应为 ELF64 的 RISC-V 可重定位文件，`bias` 显示为未定义符号。下一节提供它的定义并链接出带入口的 ELF。

第一次看工具输出，可以先找这三处。

1. 在 `readelf -h` 里找到 `Class: ELF64`、`Type: REL` 和 `Machine: RISC-V`。这里的 `REL` 表示文件等着参与链接，入口地址为 0。
2. 在符号表里找到 `UND bias`。这是 `add.c` 显式引用的外部变量。
3. 在 `objdump -dr` 的 `add_bias` 反汇编下找到引用 `bias` 的重定位。调试信息也会带来其他重定位，先读与代码相关的项目即可。

<a id="prep-ch04"></a>

## 0.4　嵌入式开发与调试

现在我们已经知道怎样做出程序文件。接着有个实际问题：你在自己的电脑上写代码，程序却要给一台 RISC-V 机器执行，手边也许没有那台机器。这一节只要分清三个工具各自做什么。

- **交叉 GCC**在 WSL 里运行，产出 RISC-V 机器指令。写和编译代码用的电脑，与最终执行这些指令的机器可以不同。
- **QEMU**在电脑上模拟一台 RISC-V 机器。它接收 ELF，然后按目标机器的规则运行里面的指令。
- **GDB**连到这台模拟机器，能喊停、单步，并查看寄存器里的值。下面我们用它确认加法的结果。

课件还区分了编译器的三个角色。**build** 是构建编译器的机器，**host** 是运行该编译器的机器，**target** 是生成的代码最终运行的机器。先记住本实验里，GCC 跑在 WSL，编出来的程序跑在 QEMU 模拟的 RV64 机器。

实验里有两个源文件。每次手敲两条编译命令再敲一条链接命令，很容易漏一步。我们把「生成哪个文件」「它依赖哪些文件」「需要时运行什么命令」写进一个 `Makefile`，再用 `make` 处理。比如 `add.c` 改了，Make 会重建 `add.o`，然后把它重新链接进 `prep.elf`。

读下面的 Makefile 时，先认冒号左边的目标和右边的依赖。下一行以 Tab 开头，是要执行的命令。`$@` 代表冒号左边的目标，`$<` 代表第一个依赖，`$^` 代表所有依赖并去重。`.PHONY` 声明 `all` 和 `clean` 这样的动作名称。

用一条构建链读下面的 Makefile。命令 `make` 先选中 `all`，从 `all` 找到 `prep.elf`，再向下找到 `start.o` 和 `add.o`。两个目标文件各自有源文件，Make 先把这两个分支准备好，再回到链接规则。

| 操作 | 会执行哪些构建动作 | 原因 |
| --- | --- | --- |
| 从空实验目录第一次构建 | 汇编 `start.o`、编译 `add.o)、链接 `prep.elf` | 目标文件和 ELF 都缺失 |
| 紧接着再运行 `make` | 无需编译或链接 | 文件及其依赖的时间戳已满足规则 |
| 只改 `add.c` | 重建 `add.o`，随后重新链接 | `start.o` 的前置依赖没有变化 |
| 运行 `make clean` | 执行删除三个构建产物的配方 | `clean` 是要求立即执行的伪目标 |

### 从目标文件到可调试的 RV64 ELF

下面要做的程序可以先用四句话读懂。入口先准备一小段供函数使用的内存，叫**栈**。接着把 **2** 和 **3** 放进两个寄存器。然后去执行 C 函数 `add_bias`，加上内存里的 **4**。函数跑完，入口留在 `done` 处，方便我们停住查看结果。

在上一节的实验目录创建这些文件。`0x80000000` 是本实验安排代码开始的位置，`0x` 表示后面的数用十六进制书写。栈顶地址按 16 字节对齐，这个约定会在 0.5 用函数调用说明。

```bash
cat > start.S <<'EOF'
    .section .text
    .globl _start
_start:
    la sp, __stack_top
    li a0, 2
    li a1, 3
    call add_bias
    .globl done
done:
    j done

    .section .data
    .balign 8
    .globl bias
bias:
    .dword 4

    .section .bss
    .balign 16
    .space 4096
    .globl __stack_top
__stack_top:
EOF
cat > Makefile <<'EOF'
CROSS := riscv64-linux-gnu-
ARCH := -march=rv64i -mabi=lp64

.PHONY: all clean
all: prep.elf

prep.elf: start.o add.o
	$(CROSS)ld --no-relax -Ttext=0x80000000 -e _start -o $@ $^

start.o: start.S
	$(CROSS)gcc $(ARCH) -g -c $< -o $@

add.o: add.c
	$(CROSS)gcc $(ARCH) -mcmodel=medany -ffreestanding -fno-pic -O2 -g -c $< -o $@

clean:
	rm -f start.o add.o prep.elf
EOF
make
riscv64-linux-gnu-readelf -h -l prep.elf
```

这里用 `-mcmodel=medany` 生成 PC 相对的静态数据寻址，允许访问链接在 `0x80000000` 附近的 `bias`。再次运行 `make`，目标应已是最新状态。修改 `add.c` 后，Make 只需重新编译对应目标文件并链接。

QEMU 的系统模拟模式提供 CPU、内存和设备模型，适合调试内核启动；用户模式适合运行另一种 ISA 的用户程序。GDB 可调试本地进程，也可连接远端目标。GCC 的 `-g` 保留调试信息，给 GDB 的 ELF 应与 QEMU 加载的版本一致。实验在第一个终端启动 QEMU，`-S` 暂停 CPU，`-gdb tcp:127.0.0.1:1234` 指定 GDB 连接地址。课件的快捷选项 `-s` 使用默认 TCP 1234 端口。

```bash
qemu-system-riscv64 -machine virt -m 128M -nographic -bios none \
  -kernel prep.elf -gdb tcp:127.0.0.1:1234 -S
```

在第二个 WSL 终端进入同一实验目录并运行 `gdb-multiarch prep.elf`。依次连接、设断点、检查执行结果。裸机没有标准输出，结果保存在 `a0` 中。

```text
(gdb) target remote 127.0.0.1:1234
(gdb) break _start
(gdb) break done
(gdb) continue
(gdb) x/5i $pc
(gdb) si
(gdb) info registers pc sp
(gdb) continue
(gdb) p/d $a0
$1 = 9
```

`si` 单步一条机器指令，`x/5i $pc` 反汇编当前位置及后续指令。退出 GDB 后，在 QEMU 窗口按 `Ctrl-a` 再按 `x` 退出模拟器。这套流程会在[第 3 章](#lab-ch03)用于定位真实内核的启动和断言。

如果跟着实验跑，可以用几处现象判断自己走到哪一步。

| 观察结果 | 可以怎样解释 |
| --- | --- |
| GDB 刚连接时停在 `0x1000` 附近 | 处理器已暂停在 QEMU 的复位入口，继续后会到达 ELF 中的 `_start` |
| `break _start` 报出 `0x80000000` | GDB 从带符号的 ELF 找到入口地址 |
| 单步一次后还显示在 `la sp, __stack_top` 那一行 | 一行伪指令可能展开为多条指令，逐条看反汇编才能确认栈指针何时设置完成 |
| 停在 `done` 时 `a0 = 9` | 入口给了 2 和 3，C 函数加上内存中的 4，并按 ABI 把结果放回 `a0` |

如果命令找不到，先按[第 1 章](#lab-ch01)核对工具版本。如果 GDB 无法连接，先看 QEMU 终端是否仍在运行、是否报告端口占用，并核对两端端口号。如果断点地址与文中不同，先用 `readelf -h prep.elf` 核对入口，再确认两个终端使用的是同一目录里的 ELF。

<a id="prep-ch05"></a>

## 0.5　RISC-V 汇编与调用约定

### 语句、寄存器和编码

先读 `add a0, a0, a1`。从右边两个操作数取值，相加后写到最左边。假如原来 `a0` 是 2、`a1` 是 3，执行完就只有 `a0` 变成 5。接下来再看到 `add a0, a0, t0`，也可以照这个办法读。

汇编里的 `done:` 是一个**标号**，给当前位置起名字，遇到 `j done` 就跳到那里。以点开头的 `.section`、`.globl`、`.balign` 是写给汇编器的指示。`li a0, 2` 这类好写好读的形式叫**伪指令**，汇编器会把它展开为实际机器指令。想亲眼看展开结果，可以运行 `riscv64-linux-gnu-objdump -d -M no-aliases prep.elf`。

基本指令把 32 位分给 opcode、寄存器、功能码和立即数等字段。内存按字节寻址，十六进制数 `0x12345678` 以小端存储时，从低地址到高地址依次为 `78 56 34 12`。使用 `C` 扩展后还可能遇到 16 位压缩指令。

| 格式 | 常见用途 | 例子 |
| --- | --- | --- |
| R | 两个源寄存器与一个目的寄存器 | `add a0, a0, a1` |
| I | 立即数运算、读内存、寄存器间接跳转 | `addi sp, sp, -16`、`ld a0, 0(sp)`、`jalr` |
| S | 把寄存器写到内存，立即数字段拆开放 | `sd ra, 8(sp)` |
| B | 比较寄存器并按 PC 相对偏移分支 | `beq a0, zero, done` |
| U | 取高位立即数或构造 PC 相对基址 | `lui`、`auipc` |
| J | PC 相对跳转并写回返回地址 | `jal ra, target` |

B/J 型偏移的最低位隐含为 0，目标按两字节粒度编码；仅实现基础 ISA 时还需要满足四字节指令对齐。算术使用寄存器和立即数，内存数据先经 load 进入寄存器。

小端序可用一张地址表记住。假定把 `0x12345678` 用 `sw` 存到地址 `0x1000`。

| 字节地址 | `0x1000` | `0x1001` | `0x1002` | `0x1003` |
| --- | --- | --- | --- | --- |
| 存入的字节 | `0x78` | `0x56` | `0x34` | `0x12` |

从 `0x1001` 单独读一字节会得到 `0x56`，从 `0x1000` 读四字节仍可还原为 `0x12345678`。小端序描述的是多字节值怎样分布在地址上，写十六进制数时仍然从最高位写起。

### 常用指令与寻址

- **算术与比较。** `add`、`sub`、`addi` 做整数算术，基本整数加减结果按 XLEN 截断。`slt`、`sltu` 分别做有符号、无符号小于比较，产生 0 或 1。
- **高位立即数。** `lui` 设置高位，`auipc` 把同类立即数加到当前 PC，可配合后续指令形成 PC 相对地址。I 型的 12 位算术立即数会符号扩展。构造 `0x12345800` 时可用 `lui t0, 0x12346` 再 `addi t0, t0, -2048`。
- **按位运算与移位。** `and/or/xor` 可屏蔽、设置和翻转位，立即数形式是 `andi/ori/xori`。`sll` 左移补零，`srl` 右移补零，`sra` 右移补符号位。立即数移位可用 `slli/srli/srai`。
- **内存读写。** `load/store` 用基址寄存器加字节偏移。例如 `lb` 对读到的字节做符号扩展，`lbu` 做零扩展。`sb/sh/sw` 写低 8/16/32 位。RV64 还可用 `ld/sd` 访问 64 位，`lw` 对 32 位读入值符号扩展，`lwu` 零扩展。
- **控制流。** `beq/bne` 比较相等，`blt/bge` 按有符号解释，`bltu/bgeu` 按无符号解释。`jal` 用 PC 加相对偏移得目标，`jalr` 用寄存器加有符号立即数并清目标地址最低位。两条基础指令都可把 `PC + 4` 写到目的寄存器，写入 `x0` 即丢弃返回地址。`j label` 是 `jal zero, label`，`ret` 对应 `jalr zero, 0(ra)`。

这些例子分别用到了寄存器寻址、立即数寻址、内存的基址加偏移和控制流的 PC 相对寻址。

用三个短例子同时练习寄存器、内存和 PC。

- **寄存器。** `addi t0, zero, -1` 让 RV64 的 `t0` 变为 `0xffffffffffffffff`。拿它与 `zero` 做 `slt` 得 1，做 `sltu` 得 0。同一组位可以按有符号或无符号解释，具体由指令决定。
- **内存。** 若 `sp = 0x80003000`，`sd ra, 8(sp)` 会把返回地址的 8 个字节写到 `0x80003008–0x8000300f`。这条指令使用偏移寻址，执行后 `sp` 仍为 `0x80003000`。
- **PC。** 假设一条未压缩的 `beq` 在 `0x1000`，目标是 `0x1010`。比较相等就把 PC 改为 `0x1010`，否则顺序到 `0x1004`。条件分支本身不会保存返回地址。

### 栈帧和 C 互操作

如果你在汇编里写「调用 `add_bias`」，C 函数怎么知道两个数放在哪？它也不能去猜。双方约定把第一个整数参数放在 `a0`，第二个放在 `a1`。返回一个整数时用 `a0`。所以实验先往 `a0` 和 `a1` 放 2 和 3，最后只要看 `a0` 里的 9。这些让不同代码可以互相调用的二进制规则叫 **ABI**，参数和返回值的位置是其中一部分。

再想想函数算完怎么回到刚才的地方。调用发生时，返回地址放在 `ra`。如果这个函数中途又调用另一个函数，新的调用会覆盖 `ra`。它就得先把原来的返回地址存进内存，回来后再读出来。**栈**就是一块方便函数临时存放这类数据的内存，`sp` 指着当前的栈顶。下面的寄存器表先读 `a0/a1`、`ra` 和 `sp` 三行，就能跟上这个例子。

| ABI 名 | 作用 | 调用约定 |
| --- | --- | --- |
| `zero` | 常量零 | 写入无效果 |
| `ra` | 返回地址 | 后续调用可能覆盖，仍需返回时先保存 |
| `sp` | 栈指针 | 栈向低地址增长，保持 16 字节对齐，退出前恢复 |
| `a0–a7` | 整数参数，放不下的按 ABI 溢出到栈 | 调用者保存仍需使用的值，结果通常用 `a0`，需要两寄存器时还用 `a1` |
| `t0–t6` | 临时寄存器 | 调用者保存跨调用仍需使用的值 |
| `s0–s11` | 保存寄存器，`s0` 还可充当帧指针 | 被调用者用到并修改时负责恢复 |
| `gp`、`tp` | 全局指针与线程指针 | 遵守平台用途，普通函数不作临时寄存器使用 |

上一节的 `_start` 用 `call add_bias` 调 C 函数，把参数放在 `a0/a1`。作为入口，它随后停在循环中。一般非叶函数需要在调用前保存外层返回地址。比如下面的汇编包装函数可以从 C 声明为 `long plus_one(long a, long b);` 并调用。

```asm
    .text
    .globl plus_one
plus_one:
    addi sp, sp, -16
    sd ra, 8(sp)
    call add_bias
    addi a0, a0, 1
    ld ra, 8(sp)
    addi sp, sp, 16
    ret
```

C 也可以用 GCC 扩展内联汇编。左边的输出约束 `=r` 让编译器分配可写寄存器，右边的 `r` 要求输入来自寄存器。若汇编还读写未由操作数表达的内存，需告知编译器相应副作用，例如使用 `"memory"` clobber。它约束编译器对内存访问的重排，硬件顺序仍由对应的 RISC-V 指令保证。

```c
long add_regs(long a, long b)
{
    long sum;
    __asm__("add %0, %1, %2" : "=r"(sum) : "r"(a), "r"(b));
    return sum;
}
```

用前面的 `plus_one` 逐步追踪返回地址。假设 caller 调用它之前的 `sp = 0x80003000`，进入 `plus_one` 时 `ra` 指向 caller 中调用后的指令。

| 执行到哪里 | `sp` | 需要留意什么 |
| --- | --- | --- |
| 入口 | `0x80003000` | `ra` 指向 caller 的继续位置 |
| `addi sp, sp, -16` 之后 | `0x80002ff0` | 给当前函数预留 16 字节，保持对齐 |
| `sd ra, 8(sp)` 之后 | `0x80002ff0` | caller 的返回地址保存在 `0x80002ff8` |
| `call add_bias` 后又返回时 | `0x80002ff0` | `a0` 是加法结果，`ra` 已被这次调用改写 |
| `ld ra, 8(sp)` 和恢复栈指针之后 | `0x80003000` | `ret` 可以跳回 caller |

在这个例子里，`sd` 和 `ld` 必须找同一个栈槽，因此先从栈读出 `ra`，再恢复 `sp`。如果漏掉 `ld ra, 8(sp)`，最后的 `ret` 会跳回 `plus_one` 内 `call add_bias` 的下一条指令。由此也可以理解叶函数为什么常常没有这组保存和恢复指令，它没有发出会改写返回地址的子调用。

**自查。** 在最低地址的字节为 `0x80` 时，RV64 的 `lb` 得到 -128，`lbu` 得到 128。可以用两个动手变式检查理解。把 0.4 节 `bias` 的定义从 `.dword 4` 改为 `.dword 7`，重新构建并启动 QEMU，预期在 `done` 看到 `a0 = 12`。再把 C 内联汇编中的 `add` 改为 `sub`，分别给两个输入 9 和 4，先预测结果 5，再通过反汇编核对生成的指令。进入[第 2 章](#lab-ch02)后，按同样方式核对启动入口何时建立栈、何时进入 C。

<a id="prep-slide-index"></a>

### 原课件索引

页码按 PDF 从第 1 页开始计数。

| 本篇 | 原课件与定位 |
| --- | --- |
| [0.1 计算机系统概述](#prep-ch01) | [ch01](https://github.com/plctlab/riscv-operating-system-mooc/blob/5605de270007566671905f197da087886655e3ed/slides/ch01-compter-system-overview.pdf)，第 4–8 页硬件与执行，第 10–25 页教学机与语言，第 27–30 页存储层次与操作系统 |
| [0.2 RISC-V 指令集架构](#prep-ch02) | [ch02](https://github.com/plctlab/riscv-operating-system-mooc/blob/5605de270007566671905f197da087886655e3ed/slides/ch02-riscv-isa-introduction.pdf)，第 5–9 页 ISA，第 11–20 页 RISC-V 与扩展，第 21–27 页寄存器、特权与陷阱 |
| [0.3 编译、汇编与链接](#prep-ch03) | [ch03](https://github.com/plctlab/riscv-operating-system-mooc/blob/5605de270007566671905f197da087886655e3ed/slides/ch03-compile-link.pdf)，第 4–8 页 GCC，第 10–13 页 ELF 与 Binutils |
| [0.4 嵌入式开发与调试](#prep-ch04) | [ch04](https://github.com/plctlab/riscv-operating-system-mooc/blob/5605de270007566671905f197da087886655e3ed/slides/ch04-embedded-development.pdf)，第 4–7 页交叉编译，第 9–13 页 GDB/QEMU，第 15–20 页 Make |
| [0.5 RISC-V 汇编与调用约定](#prep-ch05) | [ch05](https://github.com/plctlab/riscv-operating-system-mooc/blob/5605de270007566671905f197da087886655e3ed/slides/ch05-assemble-programming.pdf)，第 5–15 页语法与编码，第 17–60 页指令与寻址，第 62–77 页调用约定及 C 互操作 |

# 第一篇　从空仓库到自研启动

<a id="lab-ch01"></a>

## 第 1 章　新建 Cortex-Σ 仓库

本章区分运行构建工具的**宿主**和执行 RV64 指令的 **QEMU 来宾**。结束时应能运行交叉工具链，并拥有一个不含内核的本地学习仓库。不需要注册账号或上传课程材料。

### 1.1　准备 WSL 2 与 RISC-V 工具链

在 **Windows PowerShell** 中执行以下命令。先确认 Ubuntu 对应行的 `VERSION` 为 `2`，再打开该发行版。如果列表显示的名称有所不同，把命令中的 `Ubuntu` 替换为实际名称。

```powershell
wsl --list --verbose
wsl -d Ubuntu
```

进入 **Ubuntu 的 Bash** 后，执行本章其余终端命令。全书验收基线为 **WSL 2 / Ubuntu 26.04.1 LTS / QEMU 10.2.1 / GCC 15.2.0**；完整版本见 [环境日志](evidence/ch01/env_version.log)。在 Ubuntu 26.04 系列使用以下安装命令。其他版本不是本书的取证环境：第 4 章起需 QEMU 支持 `rv64,sstc=true`，第 13 章的可选 Svade 对照还需 `svade`、`svadu` CPU 属性。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu qemu-system-riscv gdb-multiarch python3
```

> 如果默认软件源访问缓慢，可以换用与当前 Ubuntu 发行版和架构匹配的镜像。先用 `cat /etc/os-release` 查看发行版代号，备份当前 APT 源配置，再按镜像站对应页面的说明修改软件源并重新执行 `sudo apt update`。

运行下面各条命令。每项工具都应输出版本信息；将自己的工具版本随实验记录。

```bash
git --version
make --version | head -n 1
riscv64-linux-gnu-gcc --version | head -n 1
riscv64-linux-gnu-ld --version | head -n 1
qemu-system-riscv64 --version | head -n 1
gdb-multiarch --version | head -n 1
python3 --version
```

### 1.2　建立独立的学习仓库

先解压或克隆 Cortex-Σ；从它的根目录开始下面这段。参考仓库保留这本书和可运行代码，自己的实现放在新目录 `cortex-learner/`。`.gitkeep` 是普通文件，只为 Git 保留空目录。这里只初始化新仓库，不碰参考仓库的 Git 设置。

```bash
ref=$(pwd -P)
mkdir ../cortex-learner &&
  cd ../cortex-learner &&
  cp -R "$ref/learn/01-setup/." . &&
  git init -b main &&
  git add -- .gitignore source tests benchmarks &&
  git -c user.name='OS Learner' -c user.email=learner@example.invalid \
    -c commit.gpgSign=false commit -m 'Lesson 01: 课程骨架' &&
  git switch -c develop
```

后续提交请使用自己的署名。本地学习过程中可以直接提交阶段成果；团队需要协作或发布时再阅读[第 18 章](#lab-ch18)，课程项目的要求见[附录 E](#appendix-e)。只想复跑已有章可以跳过初始化。

<a id="verify-ch01"></a>

### 1.3　检查工具与空骨架

`riscv64-linux-gnu-gcc -dumpmachine` 应报告 `riscv64-linux-gnu`。如果结果是 x86-64，先检查是否调用了宿主 GCC，不要通过更改内核编译开关来弥补。`nm` 与 `readelf` 查看 ELF 文件，GDB 通过 QEMU 调试正在运行的来宾。

```bash
riscv64-linux-gnu-gcc -dumpmachine
git status --short --branch
git branch -v
git ls-files
mkdir -p build
touch build/tool-check
git check-ignore build/tool-check
python3 "$ref/scripts/learn.py" verify 01 --tree "$PWD"
```

三个源码目录只有占位文件，工作区应没有未提交文件。**练习：** 解释为什么 `build/tool-check` 被忽略、为什么它不该出现在章间差异里。记录工具版本或团队需要的环境日志时，参照[原始环境记录](evidence/ch01/env_version.log)，不要拿旧日志冒充本轮结果。

<a id="lab-ch02"></a>

## 第 2 章　六个文件启动 RISC-V 内核：从 M 态到 S 态入口

> **动手入口：** [本章源码](learn/02-boot/) · [手动验收](#verify-ch02) · 自动验收 `python3 scripts/learn.py verify 02`。先想一想：谁先于 `s_main` 运行？

本章在 QEMU 的 RISC-V `virt` 虚拟机上启动 Cortex-Σ。你将生成一个可装载的 ELF，让 hart 0 从汇编入口建立运行环境，再用 `mret` 进入 S 态的 C 函数。通过标准是入口函数确实运行，且能从客户机物理内存读出它写入的启动标记。

| 本章起点                             | 本章终点                                             |
| ------------------------------------ | ---------------------------------------------------- |
| 第一章的目录骨架和交叉工具链已就绪   | `build/kernel.elf` 可由 QEMU 装载                  |
| 学习仓库已完成第 1 章 | 单 hart 从 `_start` 经 `m_start` 进入 `s_main` |
| 内核尚无自己的输出通道               | 用 QEMU 指令日志和内存检查验证首启                   |

### 2.1　准备启动文件骨架

顺做时，在自己的学习仓库中准备启动文件的目录。

```bash
mkdir -p source/boot source/kernel
```

按下列路径创建六个文件。后面的代码块给出每个文件的完整内容。

```text
source/
├── Makefile
├── linker.ld
├── boot/
│   ├── entry.S
│   └── mstart.S
└── kernel/
    ├── boot.h
    └── main.c
```

启动路径为 **QEMU 复位 ROM → `_start` → `m_start` → `mret` → `s_main`**。本章用 `-bios none` 跳过 OpenSBI，由自己的代码接手 M 态初始化。QEMU 的 `virt` 机器把 RAM 起点放在 `0x80000000`，本章将 ELF 的第一条指令链接到这里。这个地址属于本章的虚拟机约定。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html) · [QEMU virt 启动实现](https://github.com/qemu/qemu/blob/v10.2.0/hw/riscv/virt.c)

### 2.2　约定构建产物和装载地址

**文件 1 · `source/Makefile`**

用第一章安装的交叉 GCC 同时编译 C 和汇编，输出集中在仓库根目录的 `build/`。下面各条构建规则的配方行以 Tab 开头。

```makefile
CROSS_COMPILE ?= riscv64-linux-gnu-
QEMU ?= qemu-system-riscv64
CPUS ?= 1

CC := $(CROSS_COMPILE)gcc
BUILD := ../build
KERNEL := $(BUILD)/kernel.elf
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o

ARCH_FLAGS := -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
	-fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax -T linker.ld

.PHONY: all qemu
.DELETE_ON_ERROR:

all: $(KERNEL)

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: boot/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/mstart.o: boot/mstart.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/main.o: kernel/main.c kernel/boot.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL)
	$(QEMU) -machine virt -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic
```

`-ffreestanding` 告诉编译器这是裸机环境，`-nostdlib` 让链接器跳过宿主程序使用的启动文件与标准库。`-mcmodel=medany` 允许代码用 PC 相对寻址访问附近的符号。启动代码尚未初始化 `gp`，因此这里关闭小数据优化和链接松弛，避免生成依赖 `gp` 的访问。

**文件 2 · `source/linker.ld`**

让复位后最先执行的 `.text.boot` 位于镜像开头。ELF 使用一个可读可执行的装载段和一个可读可写的装载段。启动栈放在 `.bss` 之后，汇编可以按链接器给出的边界清零 `.bss`。

```ld
OUTPUT_ARCH(riscv)
ENTRY(_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x80000000;

    .text : {
        KEEP(*(.text.boot))
        *(.text .text.*)
    } :text

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } :text

    . = ALIGN(0x1000);

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } :data

    .bss ALIGN(8) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } :data

    .stack ALIGN(16) (NOLOAD) : {
        . += 4096;
        __stack_top = .;
    } :data
}
```

`ENTRY(_start)` 设置 ELF 头中的入口地址，`KEEP(*(.text.boot))` 把入口代码排在最前面。`__stack_top` 是 4 KiB 启动栈的高地址端，因为栈向低地址增长。链接段的读写执行标志描述 ELF 的装载布局。运行阶段的访问权限还要由 PMP 或后续的页表负责。

### 2.3　从复位入口进入 S 态

**文件 3 · `source/boot/entry.S`**

读取 `mhartid`，只让 hart 0 取得启动栈并清理 `.bss`。其他 hart 直接进入等待循环。临时 M 态陷阱入口也指向这个循环，方便从 QEMU 日志判断是否在启动阶段发生了意外陷阱。

```asm
    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    t0, mhartid
    bnez    t0, m_park

    lla     sp, __stack_top
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lbss_done
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lbss_done:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park
```

**文件 4 · `source/boot/mstart.S`**

在 M 态配置地址转换、物理访问和下一跳，再执行 `mret`。

```asm
    .equ MSTATUS_MPP_MASK, (3 << 11)
    .equ MSTATUS_MPP_S,    (1 << 11)
    .equ MSTATUS_MPIE,     (1 << 7)
    .equ MSTATUS_SIE,      (1 << 1)
    .equ PMP_TOR_RWX,      0x0f

    .section .text, "ax", @progbits
    .balign 4
    .globl m_start
    .type m_start, @function
m_start:
    csrw    satp, zero
    csrw    medeleg, zero
    csrw    mideleg, zero

    li      t0, -1
    csrw    pmpaddr0, t0
    li      t0, PMP_TOR_RWX
    csrw    pmpcfg0, t0

    csrr    t0, mstatus
    li      t1, (MSTATUS_MPP_MASK | MSTATUS_MPIE | MSTATUS_SIE)
    not     t1, t1
    and     t0, t0, t1
    li      t1, MSTATUS_MPP_S
    or      t0, t0, t1
    csrw    mstatus, t0

    lla     t0, s_main
    csrw    mepc, t0
    mret
    .size m_start, . - m_start
```

| 设置                                   | 启动时的作用                                                                              |
| -------------------------------------- | ----------------------------------------------------------------------------------------- |
| `satp = 0`                           | 使用 Bare 模式，本章按物理地址访问内存。                                                  |
| `medeleg = mideleg = 0`              | 本章暂不把陷阱委托给 S 态，第 4 章再接入 S 态陷阱入口。                                   |
| PMP 条目 0                             | 用 TOR 模式给启动所需的物理地址范围放开读、写、执行。这里采用宽范围配置，只用于教学首启。 |
| `mstatus.MPP = S`、`mepc = s_main` | 指定 `mret` 降到 S 态，并从 `s_main` 继续执行。                                       |

只写 `mepc` 会留下特权级未切换的问题。`mret` 同时使用 `MPP` 和 `mepc`，分别决定接下来在哪个特权级、从哪个地址执行。 [RISC-V 特权架构规范](https://docs.riscv.org/reference/isa/_attachments/riscv-privileged.pdf)

### 2.4　留下可检查的 S 态标记

**文件 5 · `source/kernel/boot.h`**

```c
#ifndef CORTEX_KERNEL_BOOT_H
#define CORTEX_KERNEL_BOOT_H

#define BOOT_STAGE_S_READY 0x53324f4bu

extern volatile unsigned int boot_stage;

_Noreturn void s_main(void);

#endif
```

**文件 6 · `source/kernel/main.c`**

```c
#include "boot.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

`boot_stage` 位于 `.bss`，由 `_start` 初始化为零。进入 `s_main` 后，C 代码把它改为 `0x53324f4b`。使用 `volatile` 保留这次可从虚拟机外部观察的写入。写完后 hart 进入等待循环，因此终端没有内核文字输出是本章的预期现象。

<a id="verify-ch02"></a>

### 2.5　构建、启动和取证

**动手练习：** 改 `source/kernel/boot.h` 里的标志常量，用新的 `BUILD` 重跑并读内存。标志应跟着变化；运行参考检查前恢复原值或把练习留在独立分支。结果仍为零时检查本轮 ELF、物理地址、`mepc` 和 PMP。单是没有串口输出，在本课是正常的。

在仓库根目录执行：

```bash
mkdir -p evidence/ch02
make -C source all
riscv64-linux-gnu-readelf -h -lW build/kernel.elf > evidence/ch02/elf-layout.log
riscv64-linux-gnu-nm -n build/kernel.elf > evidence/ch02/kernel-symbols.log
riscv64-linux-gnu-objdump -d build/kernel.elf > evidence/ch02/kernel-disasm.log
grep -E ' (_start|m_start|s_main|boot_stage)$' evidence/ch02/kernel-symbols.log
```

在 `elf-layout.log` 中确认目标为 RISC-V，入口为 `0x80000000`。记下最后一条命令显示的 `boot_stage` 地址，下一步要检查这块物理内存。

用 QEMU 监视器启动同一个 ELF，同时记录启动指令块和异常。

```bash
qemu-system-riscv64 -machine virt -bios none -kernel build/kernel.elf \
  -m 128M -smp 1 -display none -serial none -monitor stdio \
  -d in_asm,int -D evidence/ch02/qemu-boot.log
```

等 QEMU 出现 `(qemu)` 提示符后，输入下面的监视器命令。将 `0x地址` 换成上一步读到的十六进制地址，例如符号表显示 `0000000080001000` 时填 `0x80001000`。

```text
stop
info registers
xp /1wx 0x地址
quit
```

`stop` 暂停客户机，`info registers` 显示当前寄存器，`xp /1wx` 从指定物理地址读出一个 32 位十六进制字。记录实际读取结果，再用 `kernel-disasm.log` 对照 QEMU 日志中的地址。日志应该能看到 `mret` 所在指令块和 `s_main` 对应的后续指令块，寄存器中的 PC 应落在入口函数的等待循环附近。

| 检查项         | 通过标准                                                                                  | 优先排查                                                           |
| -------------- | ----------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| ELF 装载       | 入口为 `0x80000000`，符号表可找到 `_start`、`m_start`、`s_main` 和 `boot_stage` | 交叉编译前缀、链接脚本、`.text.boot` 顺序                        |
| 特权级切换     | 日志中先看到 `mret`，随后匹配到 `s_main` 的指令地址                                   | `mepc`、`MPP`、PMP 及日志中的异常记录                          |
| C 入口实际运行 | `xp /1wx` 读到 `0x53324f4b`                                                           | 符号地址是否来自本次 ELF、客户机是否已运行、PC 是否进入 `m_park` |

书中这版代码在 QEMU 10.2.1 上实测读到 `0000000080001000: 0x53324f4b`。当时 `mepc` 为 `0x80000098`，与符号表里的 `s_main` 一致。重新构建后以当前符号表和监视器的读数为准。

在 `evidence/ch02/` 保存 ELF 布局、符号表、反汇编、QEMU 原始日志和监视器读数。文件内容和监视器读数来自本轮实际执行。仅构建成功时，验收只能记到 ELF 产出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch03"></a>

## 第 3 章　串口、断言与 GDB

> **动手入口：** [本章源码](learn/03-uart/) · [手动验收](#verify-ch03) · 自动验收 `python3 scripts/learn.py verify 03`。先想一想：怎样区分「安静」和「故障」？

第二章已经能在 QEMU 中从 M 态进入 `s_main`。本章为这条启动链加上三种观察手段：串口显示正常进度，断言在条件失败时打印出错位置，GDB 在启动指令处停下来检查寄存器和内存。

| 完成项       | 可观察结果                                                        |
| ------------ | ----------------------------------------------------------------- |
| 串口轮询发送 | 正常镜像输出 S 态启动消息和进入等待循环的消息                     |
| 内核断言     | 故障测试镜像输出断言表达式、文件和行号，随后停止推进              |
| GDB 远程调试 | 在 `_start`、`s_main` 和 `uart_puts` 命中断点，读出启动标记 |

### 3.1　准备串口和断言构建

在 Ubuntu 的项目根目录执行。正常启动与断言测试各用自己的构建目录，可以分别重跑。

```bash
mkdir -p source/drivers evidence/ch03
```

### 3.2　通过 UART 输出第一行消息

QEMU `virt` 的 UART0 是映射到 `0x10000000` 的 16550 兼容设备。C 代码通过 `volatile` 字节指针读写设备寄存器。发送一个字符前，先轮询线路状态寄存器 `LSR` 的第 5 位，等发送保持寄存器腾空后再写入。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html) · [QEMU virt 的 UART 定义](https://github.com/qemu/qemu/blob/v10.2.0/hw/riscv/virt.c)

| 偏移         | 寄存器                        | 本章用途                                                                  |
| ------------ | ----------------------------- | ------------------------------------------------------------------------- |
| `0`、`1` | `THR`、`IER` 或分频锁存器 | 由 `LCR` 的 `DLAB` 位选择。平时发送字符和控制中断，初始化时写入分频值 |
| `2`        | `FCR`                       | 启用并清空 FIFO                                                           |
| `3`        | `LCR`                       | 切换 `DLAB` 并选择 8N1                                                  |
| `5`        | `LSR`                       | 检查发送保持寄存器是否为空                                                |

**新增 `source/drivers/uart.h`**

```c
#ifndef CORTEX_DRIVERS_UART_H
#define CORTEX_DRIVERS_UART_H

void uart_init(void);
void uart_putc(char ch);
void uart_puts(const char *text);

#endif
```

**新增 `source/drivers/uart.c`**

```c
#include "uart.h"

enum {
    UART0_BASE = 0x10000000u,
    UART_THR = 0,
    UART_IER = 1,
    UART_DLL = 0,
    UART_DLM = 1,
    UART_FCR = 2,
    UART_LCR = 3,
    UART_LSR = 5,
};

enum {
    UART_LCR_8N1 = 0x03,
    UART_LCR_DLAB = 0x80,
    UART_FCR_ENABLE_CLEAR = 0x07,
    UART_LSR_THR_EMPTY = 1u << 5,
    UART_DIVISOR_115200 = 2,
};

static volatile unsigned char *const uart0 =
    (volatile unsigned char *)UART0_BASE;

void uart_init(void)
{
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_IER] = 0;
    uart0[UART_LCR] = UART_LCR_DLAB | UART_LCR_8N1;
    uart0[UART_DLL] = UART_DIVISOR_115200;
    uart0[UART_DLM] = 0;
    uart0[UART_LCR] = UART_LCR_8N1;
    uart0[UART_FCR] = UART_FCR_ENABLE_CLEAR;
}

void uart_putc(char ch)
{
    while ((uart0[UART_LSR] & UART_LSR_THR_EMPTY) == 0) {
    }
    uart0[UART_THR] = (unsigned char)ch;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text++);
    }
}
```

这里的分频值按 UART 输入时钟 `3 686 400 Hz` 和 16 倍采样计算，`3 686 400 / (16 × 115 200) = 2`。写完分频之后清除 `DLAB`，随后对偏移 `0` 的写入才会送到发送寄存器。驱动关闭串口中断，本章只使用轮询发送。

**第一次更新 `source/kernel/main.c`**

```c
#include "boot.h"
#include "../drivers/uart.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

在 `source/Makefile` 中，将 `OBJECTS` 改为：

```makefile
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
	$(BUILD)/uart.o
```

将 `main.o` 规则替换为下面的规则，并紧接着加入 `uart.o` 规则：

```makefile
$(BUILD)/main.o: kernel/main.c kernel/boot.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

在仓库根目录运行 `make -C source qemu`。看到 `[boot] Cortex-Sigma reached S-mode` 后，先按 **Ctrl+A**，松开再按 **X** 退出 QEMU。现在可以独立提交串口这一步。

```bash
git add -- source/Makefile source/drivers/uart.h \
  source/drivers/uart.c source/kernel/main.c
git diff --cached --check
git commit -m "feat(ch03): 输出 S 态启动串口日志"
```

### 3.3　加入内核断言和独立的故障测试

`KASSERT` 在给定条件为假时调用 `panic_at`，把表达式文字、源文件名和行号写到串口，然后停在等待循环。这个断言用于内核主动检查条件，CPU 异常的入口与分发在第 4 章实现。故障示例在串口初始化完成之后触发，以便能看到诊断。

**新增 `source/kernel/panic.h`**

```c
#ifndef CORTEX_KERNEL_PANIC_H
#define CORTEX_KERNEL_PANIC_H

_Noreturn void panic_at(const char *file, unsigned int line,
                        const char *condition);

#define KASSERT(condition) \
    do { \
        if (!(condition)) { \
            panic_at(__FILE__, __LINE__, #condition); \
        } \
    } while (0)

#endif
```

**新增 `source/kernel/panic.c`**

```c
#include "panic.h"
#include "../drivers/uart.h"

static void print_line_number(unsigned int line)
{
    char digits[10];
    unsigned int count = 0;

    do {
        digits[count++] = (char)('0' + line % 10u);
        line /= 10u;
    } while (line != 0u);

    while (count != 0u) {
        uart_putc(digits[--count]);
    }
}

_Noreturn void panic_at(const char *file, unsigned int line,
                        const char *condition)
{
    uart_puts("[panic] assertion failed: ");
    uart_puts(condition);
    uart_puts(" at ");
    uart_puts(file);
    uart_putc(':');
    print_line_number(line);
    uart_puts("\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

**再次更新 `source/kernel/main.c`**

```c
#include "boot.h"
#include "panic.h"
#include "../drivers/uart.h"

volatile unsigned int boot_stage;

_Noreturn void s_main(void)
{
    boot_stage = BOOT_STAGE_S_READY;
    uart_init();
    uart_puts("[boot] Cortex-Sigma reached S-mode\n");

    KASSERT(boot_stage == BOOT_STAGE_S_READY);
#if CORTEX_PANIC_TEST
    KASSERT(0 && "ch03 forced panic");
#endif
    uart_puts("[boot] assertions passed; entering idle\n");

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

继续更新 `source/Makefile`。将这两个可覆盖变量放到 `CPUS ?= 1` 之后，再用下方声明替换 `OBJECTS` 和 `.PHONY`。

```makefile
PANIC_TEST ?= 0
GDB_PORT ?= 1234
```

```makefile
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
	$(BUILD)/uart.o $(BUILD)/panic.o

.PHONY: all qemu qemu-gdb
```

替换 `main.o` 规则，保留上一步的 `uart.o` 规则，并加入 `panic.o` 规则：

```makefile
$(BUILD)/main.o: kernel/main.c kernel/boot.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PANIC_TEST=$(PANIC_TEST) -c $< -o $@

$(BUILD)/panic.o: kernel/panic.c kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

将下面的目标添加到文件末尾：

```makefile
qemu-gdb: $(KERNEL)
	$(QEMU) -machine virt -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic -S -gdb tcp:127.0.0.1:$(GDB_PORT)
```

<a id="verify-ch03"></a>

### 3.4　分别验证正常启动和断言失败

**动手练习：** 对比断在 `s_main` 和等待一行串口消息；串口驱动本身卡住时，哪种能定位进度？脱离后退出 QEMU。连不上时先查 QEMU 是否按调试模式启动、本机回环端口 1234 是否空闲，不要用旧 ELF 的符号。

以下两条命令在仓库根目录依次运行。每次看到预期结果后，用 **Ctrl+A**、**X** 退出 QEMU，再运行下一条。

```bash
make -C source qemu 2>&1 | tee evidence/ch03/serial-normal.log
make -C source BUILD=../build/ch03-panic PANIC_TEST=1 qemu \
  2>&1 | tee evidence/ch03/serial-panic.log
```

正常镜像应先打印 S 态消息，再打印 `[boot] assertions passed; entering idle`。故障测试镜像应先打印 S 态消息，随后出现 `[panic] assertion failed: 0 && "ch03 forced panic" at kernel/main.c:` 和实际行号，之后应停住。这里用单独的 `BUILD` 路径编译故障镜像，因为 Make 按文件时间判断是否重编，仅修改 `PANIC_TEST` 可能复用旧的 `main.o`。

### 3.5　用 GDB 检查启动路径

**终端一**在项目根目录启动等待调试的 QEMU。终端此时通常没有启动消息，因为 `-S` 会暂停客户机，等待 GDB 控制执行。调试端口绑定在本机回环地址。 [QEMU 的 GDB 调试文档](https://www.qemu.org/docs/master/system/gdb.html)

```bash
cd ~/cortex-sigma
make -C source qemu-gdb
```

**终端二**从同一项目根目录加载这次构建的正常镜像，避免调试符号和客户机镜像错配。

```bash
cd ~/cortex-sigma
gdb-multiarch -q build/kernel.elf
```

在 GDB 提示符中逐条输入以下命令。用 `hbreak *符号` 将断点放在函数或入口的第一条指令。两次 `continue` 会分别停在 `_start` 和 `s_main`。

```gdb
set logging file evidence/ch03/gdb-boot.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *_start
hbreak *s_main
continue
x/4i $pc
info registers pc
continue
info registers pc sp
p/x $mepc
x/wx &boot_stage
hbreak *uart_puts
continue
x/wx &boot_stage
detach
set logging enabled off
quit
```

| 停点                     | 预期结果                                                          |
| ------------------------ | ----------------------------------------------------------------- |
| `_start`               | `pc` 为 `0x80000000`                                          |
| `s_main` 第一条指令    | `pc` 与 `mepc` 一致，`sp` 指向启动栈，`boot_stage` 仍为零 |
| 第一次进入 `uart_puts` | `boot_stage` 已写成 `0x53324f4b`                              |

`detach` 会让 QEMU 中的内核继续执行。回到终端一，看到正常日志后按 **Ctrl+A**、**X** 退出。如果端口 1234 已被占用，在启动 QEMU 时用 `make -C source GDB_PORT=1235 qemu-gdb`，同时把 GDB 的连接端口改为 1235。

本章示例实测在 `0x80000000` 命中 `_start`，进入 `s_main` 时 `mepc` 为 `0x80000098`，启动标记为零。到达 `uart_puts` 时，标记已变为 `0x53324f4b`。断言测试输出了 `kernel/main.c:15`。重新构建时，地址和行号以实际输出为准。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

# 第二篇　接管硬件并进入用户态

<a id="lab-ch04"></a>

## 第 4 章　S 态陷阱、时钟与第一次中断

> **动手入口：** [本章源码](learn/04-traps/) · [手动验收](#verify-ch04) · 自动验收 `python3 scripts/learn.py verify 04`。先想一想：每次陷阱都要跨过一条指令吗？

第三章用串口和 GDB 观察了内核启动。本章让内核在运行中接住两类事件：先主动执行一次 `ecall`，验证 S 态陷阱入口和 `sret` 返回，再让时钟硬件异步触发三次定时器中断。第三次中断后关闭定时器中断，主流程打印验收结果。

### 4.1　准备陷阱实验

在 Ubuntu 项目根目录执行。演示仍使用 QEMU `virt`、单 hart、Bare 地址转换和 `-bios none`。本章为虚拟 CPU 显式启用 **Sstc**，让 S 态使用 `stimecmp` 管理自己的时钟。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

```bash
mkdir -p evidence/ch04
```

| 事件                      | `scause`             | 返回点                                    |
| ------------------------- | ---------------------- | ----------------------------------------- |
| 在 S 态主动执行 `ecall` | `0x0000000000000009` | `sepc + 4`，跳过这条固定为 4 字节的指令 |
| S 态时钟中断              | `0x8000000000000005` | 保留 `sepc`，继续被打断的执行           |

RV64 的 `scause` 最高位区分中断与同步异常。硬件进入 S 态陷阱时写入 `sepc`、`scause` 等 CSR，清除 `sstatus.SIE` 并跳到 `stvec`，通用寄存器由入口代码保存。 [RISC-V S 态架构规范](https://docs.riscv.org/reference/isa/priv/supervisor.html)

### 4.2　在 M 态配置委托和时钟权限

在 `source/boot/mstart.S` 中保留第二章的 `csrw satp, zero`。紧接它的两条清零委托指令替换为下面这段，后续 PMP 和 `mret` 流程照旧。

```asm
    li      t0, (1 << 9)
    csrw    medeleg, t0

    li      t0, (1 << 5)
    csrw    mideleg, t0

    li      t0, (1 << 1)
    csrs    mcounteren, t0

    li      t0, 0x8000000000000000
    csrs    menvcfg, t0
```

`medeleg[9]` 将 S 态的 `ecall` 委托给 S 态，`mideleg[5]` 委托 S 态时钟中断。`mcounteren.TM` 和 `menvcfg.STCE` 允许 S 态访问时间计数器及比较寄存器。本章的 `ecall` 只用于内部自检，用户态系统调用在后续章节接入。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

### 4.3　保存寄存器并建立陷阱入口

**新增 `source/kernel/trap_entry.S`**

```asm
    .section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    addi    sp, sp, -128
    sd      ra,   0(sp)
    sd      t0,   8(sp)
    sd      t1,  16(sp)
    sd      t2,  24(sp)
    sd      t3,  32(sp)
    sd      t4,  40(sp)
    sd      t5,  48(sp)
    sd      t6,  56(sp)
    sd      a0,  64(sp)
    sd      a1,  72(sp)
    sd      a2,  80(sp)
    sd      a3,  88(sp)
    sd      a4,  96(sp)
    sd      a5, 104(sp)
    sd      a6, 112(sp)
    sd      a7, 120(sp)

    call    s_trap_dispatch

    ld      ra,   0(sp)
    ld      t0,   8(sp)
    ld      t1,  16(sp)
    ld      t2,  24(sp)
    ld      t3,  32(sp)
    ld      t4,  40(sp)
    ld      t5,  48(sp)
    ld      t6,  56(sp)
    ld      a0,  64(sp)
    ld      a1,  72(sp)
    ld      a2,  80(sp)
    ld      a3,  88(sp)
    ld      a4,  96(sp)
    ld      a5, 104(sp)
    ld      a6, 112(sp)
    ld      a7, 120(sp)
    addi    sp, sp, 128
    sret
    .size s_trap_entry, . - s_trap_entry
```

中断可能发生在任意指令附近，所以在调用 C 函数前保护 `ra`、`t0–t6` 和 `a0–a7`。其余按本章整数调用约定由被调用函数保持，或者由 ABI 保留其用途。本章陷阱使用当前内核栈，入口保持栈的 16 字节对齐，处理期间保持全局中断关闭。这套入口的适用范围是当前单 hart 的 S 态内核执行流。用户态进入内核时，再引入完整的陷阱帧与内核栈切换。

### 4.4　分发异常和定时器中断

**新增 `source/kernel/trap.h`**

```c
#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

void trap_init(void);
void trap_self_test(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);

#endif
```

**新增 `source/kernel/trap.c`**

```c
#include "trap.h"
#include "panic.h"
#include "../drivers/uart.h"

enum {
    CAUSE_S_ECALL = 9,
    CAUSE_S_TIMER = 5,
    SSTATUS_SIE = 1u << 1,
    SIE_STIE = 1u << 5,
    TIMER_INTERVAL = 1000000,
    TIMER_LIMIT = 3,
};

#define SCAUSE_INTERRUPT (1ul << 63)

extern void s_trap_entry(void);

static volatile unsigned int ecall_count;
static volatile unsigned int ticks;
static unsigned long timer_deadline;

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

static void arm_timer(unsigned long now)
{
    timer_deadline = now + TIMER_INTERVAL;
    __asm__ volatile ("csrw 0x14d, %0" :: "r"(timer_deadline) : "memory");
}

void trap_init(void)
{
    __asm__ volatile ("csrw stvec, %0" :: "r"(s_trap_entry) : "memory");
}

void trap_self_test(void)
{
    unsigned int before = ecall_count;
    __asm__ volatile ("ecall" ::: "memory");
    KASSERT(ecall_count == before + 1);
}

void timer_demo_start(void)
{
    arm_timer(read_time());
    __asm__ volatile ("csrs sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
    __asm__ volatile ("csrs sstatus, %0" :: "r"((unsigned long)SSTATUS_SIE) : "memory");
}

unsigned int timer_demo_ticks(void)
{
    return ticks;
}

static void print_csr(const char *name, unsigned long value)
{
    static const char digits[] = "0123456789abcdef";

    uart_puts(name);
    uart_puts("0x");
    for (int shift = 60; shift >= 0; shift -= 4) {
        uart_putc(digits[(value >> shift) & 0xful]);
    }
    uart_puts("\n");
}

void s_trap_dispatch(void)
{
    unsigned long cause;
    unsigned long pc;
    unsigned long value;
    __asm__ volatile ("csrr %0, scause" : "=r"(cause));
    __asm__ volatile ("csrr %0, sepc" : "=r"(pc));

    if (cause == CAUSE_S_ECALL) {
        ++ecall_count;
        __asm__ volatile ("csrw sepc, %0" :: "r"(pc + 4) : "memory");
        return;
    }

    if (cause == (SCAUSE_INTERRUPT | CAUSE_S_TIMER)) {
        unsigned long now = read_time();

        if (now >= timer_deadline) {
            ++ticks;
            if (ticks == TIMER_LIMIT) {
                __asm__ volatile ("csrc sie, %0"
                                  :: "r"((unsigned long)SIE_STIE) : "memory");
            } else {
                arm_timer(now);
            }
        }
        return;
    }

    __asm__ volatile ("csrr %0, stval" : "=r"(value));
    print_csr("[trap] scause=", cause);
    print_csr("[trap] sepc=", pc);
    print_csr("[trap] stval=", value);
    panic_at(__FILE__, __LINE__, "unexpected S-mode trap");
}
```

`0x14d` 是 `stimecmp` 的 CSR 编号。当 `time >= stimecmp` 时，定时器产生待处理中断。代码先设比较值，再打开 `sie.STIE` 和 `sstatus.SIE`。每次到期用当前时间加间隔重新设定比较值，第三次则关闭 `sie.STIE`。比较值更新后，待决位的变化可能有延迟，所以处理程序用 `now >= timer_deadline` 再确认一次，避免提前收到的中断重复增加计数。 [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

`TIMER_INTERVAL` 的单位是时间计数器刻度。QEMU `virt` 默认以 10 MHz 时间基准工作，在本章配置下每隔约 100 毫秒到期一次。 [QEMU RISC-V ACLINT 定义](https://github.com/qemu/qemu/blob/v10.2.0/include/hw/intc/riscv_aclint.h)

### 4.5　接入启动流程和构建

在 `source/kernel/main.c` 的头文件列表加入 `#include "trap.h"`。把下面代码插入第三章的 `[boot] assertions passed; entering idle` 输出**之前**。保留原来的串口初始化、故障镜像开关和最后的等待循环。

```c
    trap_init();
    trap_self_test();
    uart_puts("[trap] S-mode ecall returned\n");

    timer_demo_start();
    while (timer_demo_ticks() < 3) {
    }
    KASSERT(timer_demo_ticks() == 3);
    uart_puts("[timer] received 3 supervisor interrupts\n");
```

这里用短轮询等到第三次中断，便于先验证时钟交付。定时器事件由 QEMU 触发，主循环只观察中断处理程序更新的计数。将 `[boot] assertions passed; entering idle` 留在最后，就能从日志看出控制流回到了主流程。

在 `source/Makefile` 顶部的可覆盖变量后加入：

```makefile
QEMU_CPU ?= rv64,sstc=true
```

在 `OBJECTS` 末尾加上 `$(BUILD)/trap_entry.o $(BUILD)/trap.o`。在 `main.o` 的依赖列表中加上 `kernel/trap.h`，保留第三章的其他依赖与 `PANIC_TEST` 参数。加入下面两条规则，配方行用 Tab 缩进。

```makefile
$(BUILD)/trap_entry.o: kernel/trap_entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/trap.o: kernel/trap.c kernel/trap.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

给 `qemu` 和 `qemu-gdb` 的调用都加上 `-cpu $(QEMU_CPU)`。两个目标的 QEMU 命令首行应相同：

```makefile
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
```

<a id="verify-ch04"></a>

### 4.6　用串口和 GDB 验收

**动手练习：** 解释为什么中断路径不改返回 PC，以及 `ecall` 的加 4 为什么不能照搬到故障和压缩指令。

在仓库根目录执行。看到最后一行启动信息后，按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch04 qemu 2>&1 | tee evidence/ch04/serial.log
```

预期启动顺序如下：

```text
[boot] Cortex-Sigma reached S-mode
[trap] S-mode ecall returned
[timer] received 3 supervisor interrupts
[boot] assertions passed; entering idle
```

另开两个终端。终端一运行 `make -C source BUILD=../build/ch04 qemu-gdb`，终端二运行 `gdb-multiarch -q build/ch04/kernel.elf`。在 GDB 执行：

```gdb
set logging file evidence/ch04/gdb-traps.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
x/i $sepc
continue
p/x $scause
p/x $sepc
x/i $sepc
detach
set logging enabled off
quit
```

第一次断点处，`scause` 应为 `0x9`，`sepc` 指向 `ecall`。第二次应为 `0x8000000000000005`，`sepc` 指向等待过程中被打断的指令。脱离 GDB 后，让 QEMU 继续运行到串口打印三次中断的验收消息，再退出。

| 现象                             | 优先排查                                                                                        |
| -------------------------------- | ----------------------------------------------------------------------------------------------- |
| 只有 S 态启动消息                | 检查 `stvec`、`medeleg[9]` 和 `ecall` 分支对 `sepc` 的更新                              |
| `ecall` 已返回，等不到时钟中断 | 检查 QEMU 的 Sstc 开关、`menvcfg.STCE`、`mcounteren.TM`、`mideleg[5]` 和两级 S 态中断使能 |
| 第一次中断后反复卡在同一位置     | 对照 `stimecmp` 与 `time`，核对重新设定比较值的逻辑，还要检查时钟分支是否保留了原 `sepc`  |

本章示例已在 QEMU 10.2.1 上验证。GDB 分别读到 `scause=0x9` 和 `scause=0x8000000000000005`，串口输出了三次时钟中断的验收消息。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch05"></a>

## 第 5 章　物理页分配与 Sv39

> **动手入口：** [本章源码](learn/05-sv39/) · [手动验收](#verify-ch05) · 自动验收 `python3 scripts/learn.py verify 05`。先想一想：不同地址能指向同一份字节吗？

第四章已经能接住 S 态陷阱。本章先从内核镜像末尾划出可分配的物理页，再建立三级页表。切到 Sv39 后，用两个不同的虚拟地址读写同一物理页，最后用一份独立镜像验证未映射地址确实触发缺页。

### 5.1　确定内存布局

```bash
mkdir -p source/mm evidence/ch05
```

本章沿用 QEMU `virt` 的 128 MiB RAM 配置。内核从 `0x80000000` 启动，本章只管理前 64 MiB，计入内核及页表占用。其余 RAM 留待后续按设备树发现和登记。

| 范围                                           | 用途                         | 打开分页后的权限         |
| ---------------------------------------------- | ---------------------------- | ------------------------ |
| `0x80000000` 到 `__kernel_rw_start` 之前   | 启动代码、内核代码和只读数据 | 恒等映射，读、执行       |
| `__kernel_rw_start` 到 `__kernel_end` 之前 | 可写数据、BSS、启动栈        | 恒等映射，读、写         |
| `__kernel_end` 到 `0x84000000` 之前        | 物理页分配池                 | 恒等映射，读、写         |
| `0x10000000` 起的 4 KiB                      | UART 所在的设备页            | 恒等映射，读、写         |
| `0x40000000` 起的 4 KiB                      | 一张物理页的额外映射         | 读、写，用于验证地址转换 |
| `0x00000000` 起的 4 KiB                      | 空地址保护                   | 留空                     |

在 `source/linker.ld` 中找到 `.data` 之前的 `. = ALIGN(0x1000);`，在它后面增加 `__kernel_rw_start = .;`。在 `.stack` 结束后、`SECTIONS` 闭合前增加 `__kernel_end = ALIGN(0x1000);`。第一个符号划分只读与可写映射，第二个符号避开镜像和当前启动栈，并把分配池起点向上对齐到页边界。此处只读数据随代码共用可执行映射，后续可以再细分权限。

### 5.2　分配、清零和归还物理页

分配器有两个来源：从未使用的页面按地址递增取出，归还的页面挂入空闲链表并优先复用。每页的状态记录用于拒绝重复归还。新取出或复用的页面都先清零，页表可以直接用零表示无效项。本章在单 hart 上调用它，时钟演示已经结束，陷阱处理程序也不会调用分配器。

**新增 `source/mm/page.h`**

```c
#ifndef CORTEX_MM_PAGE_H
#define CORTEX_MM_PAGE_H

#define PAGE_SIZE 4096ul
#define RAM_BASE  0x80000000ul
#define RAM_LIMIT 0x84000000ul

void page_init(void);
void *page_alloc(void);
void page_free(void *page);
void page_self_test(void);

#endif
```

**新增 `source/mm/page.c`**

```c
#include "page.h"
#include "../kernel/panic.h"

#define RAM_PAGE_COUNT ((RAM_LIMIT - RAM_BASE) / PAGE_SIZE)

struct free_page {
    struct free_page *next;
};

extern char __kernel_end[];

static unsigned long first_page;
static unsigned long next_page;
static struct free_page *free_pages;
static unsigned char allocated[RAM_PAGE_COUNT];

static unsigned long page_index(unsigned long address)
{
    return (address - RAM_BASE) / PAGE_SIZE;
}

void page_init(void)
{
    KASSERT(first_page == 0);
    first_page = (unsigned long)__kernel_end;
    KASSERT(first_page >= RAM_BASE && first_page < RAM_LIMIT);
    KASSERT((first_page & (PAGE_SIZE - 1)) == 0);
    next_page = first_page;
}

void *page_alloc(void)
{
    unsigned long address;

    KASSERT(first_page != 0);
    if (free_pages != 0) {
        address = (unsigned long)free_pages;
        free_pages = free_pages->next;
    } else {
        if (next_page == RAM_LIMIT) {
            return 0;
        }
        address = next_page;
        next_page += PAGE_SIZE;
    }

    allocated[page_index(address)] = 1;
    unsigned long *words = (unsigned long *)address;

    for (unsigned long i = 0; i < PAGE_SIZE / sizeof(*words); ++i) {
        words[i] = 0;
    }
    return words;
}

void page_free(void *page)
{
    unsigned long address = (unsigned long)page;

    KASSERT(address >= first_page && address < next_page);
    KASSERT((address & (PAGE_SIZE - 1)) == 0);
    KASSERT(allocated[page_index(address)] != 0);

    allocated[page_index(address)] = 0;
    struct free_page *entry = page;
    entry->next = free_pages;
    free_pages = entry;
}

void page_self_test(void)
{
    unsigned long *first = page_alloc();
    unsigned long *second = page_alloc();

    KASSERT(first != 0 && second != 0 && first != second);
    first[0] = 0x55aaul;
    first[PAGE_SIZE / sizeof(*first) - 1] = 0xaa55ul;
    page_free(first);

    unsigned long *reused = page_alloc();
    KASSERT(reused == first);
    for (unsigned long i = 0; i < PAGE_SIZE / sizeof(*reused); ++i) {
        KASSERT(reused[i] == 0);
    }

    page_free(reused);
    page_free(second);
}
```

空闲链表的指针存放在已归还的页面内。重新分配时先读出下一个指针，随后清零整页。运行到 Sv39 之后，这批物理页仍有同地址的内核映射，分配器中的指针可以继续使用。

### 5.3　建立三级页表并切换 satp

Sv39 的低 12 位是页内偏移，以上三组 9 位从高到低分别是 VPN[2]、VPN[1]、VPN[0]。每级页表有 512 项，每个 PTE 占 8 字节，因此一张页表正好是 4 KiB。本章只在第 0 级放 4 KiB 叶项。上两级的非叶项只设 `V` 并记录下一级页表的物理页号。 [RISC-V Sv39 与 S 态地址转换规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

**新增 `source/mm/vm.h`**

```c
#ifndef CORTEX_MM_VM_H
#define CORTEX_MM_VM_H

void vm_init(void);

#endif
```

**新增 `source/mm/vm.c`**

```c
#include "vm.h"
#include "page.h"
#include "../kernel/panic.h"

#define UART0_PA 0x10000000ul
#define ALIAS_VA 0x40000000ul
#define SATP_SV39 (8ul << 60)

enum {
    PTE_V = 1u << 0,
    PTE_R = 1u << 1,
    PTE_W = 1u << 2,
    PTE_X = 1u << 3,
    PTE_A = 1u << 6,
    PTE_D = 1u << 7,
};

extern char __kernel_rw_start[];

static unsigned long pte_from_pa(unsigned long pa)
{
    return (pa >> 12) << 10;
}

static unsigned long pa_from_pte(unsigned long pte)
{
    return (pte >> 10) << 12;
}

static unsigned long *new_table(void)
{
    unsigned long *table = page_alloc();
    KASSERT(table != 0);
    return table;
}

static void map_page(unsigned long *table, unsigned long va,
                     unsigned long pa, unsigned long perm)
{
    KASSERT(((va | pa) & (PAGE_SIZE - 1)) == 0);

    for (int level = 2; level > 0; --level) {
        unsigned int index = (va >> (12 + 9 * level)) & 0x1ffu;
        unsigned long entry = table[index];

        if ((entry & PTE_V) == 0) {
            unsigned long *next = new_table();
            entry = pte_from_pa((unsigned long)next) | PTE_V;
            table[index] = entry;
        }
        KASSERT((entry & (PTE_R | PTE_W | PTE_X)) == 0);
        table = (unsigned long *)pa_from_pte(entry);
    }

    unsigned int index = (va >> 12) & 0x1ffu;
    KASSERT((table[index] & PTE_V) == 0);
    table[index] = pte_from_pa(pa) | perm | PTE_V | PTE_A;
    if ((perm & PTE_W) != 0) {
        table[index] |= PTE_D;
    }
}

void vm_init(void)
{
    unsigned long *root = new_table();
    unsigned long rw_start = (unsigned long)__kernel_rw_start;

    for (unsigned long pa = RAM_BASE; pa < RAM_LIMIT; pa += PAGE_SIZE) {
        unsigned long perm = pa < rw_start ? PTE_R | PTE_X : PTE_R | PTE_W;
        map_page(root, pa, pa, perm);
    }
    map_page(root, UART0_PA, UART0_PA, PTE_R | PTE_W);

    volatile unsigned long *identity = page_alloc();
    KASSERT(identity != 0);
    map_page(root, ALIAS_VA, (unsigned long)identity, PTE_R | PTE_W);

    unsigned long satp = SATP_SV39 | ((unsigned long)root >> 12);
    unsigned long actual;
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(satp) : "memory");
    __asm__ volatile ("csrr %0, satp" : "=r"(actual));
    KASSERT(actual == satp);

    volatile unsigned long *alias = (volatile unsigned long *)ALIAS_VA;
    *identity = 0x53563339ul;
    KASSERT(*alias == 0x53563339ul);
    *alias = 0x434f5254ul;
    KASSERT(*identity == 0x434f5254ul);
}
```

根页表的物理页号写到 `satp.PPN`，`MODE=8` 选择 Sv39，本章用 ASID 0。写完 `satp` 紧接 `sfence.vma zero, zero`，让当前 hart 按新页表执行。代码、栈、数据和 UART 的恒等映射保证切换以后当前指令流还能继续。叶项预置 `A`，可写叶项也预置 `D`；本章暂不根据这两位追踪访问和写入。 [RISC-V satp 与 SFENCE.VMA 规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

### 5.4　接入启动和缺页测试

在 `source/boot/mstart.S` 中把写入 `medeleg` 前的 `li t0, (1 << 9)` 改成下面的掩码，保留原来的 `csrw medeleg, t0`。这样指令、读和写缺页都能从 S 态交给第四章的陷阱处理程序。

```asm
    li      t0, ((1 << 9) | (1 << 12) | (1 << 13) | (1 << 15))
```

在 `source/kernel/main.c` 增加 `#include "../mm/page.h"` 和 `#include "../mm/vm.h"`。在打印三次时钟中断之后、最后一条启动消息之前加入：

```c
    page_init();
    page_self_test();
    uart_puts("[mm] page reuse and zeroing passed\n");

    vm_init();
    uart_puts("[vm] Sv39 enabled; alias read/write passed\n");

#if CORTEX_VM_FAULT_TEST
    uart_puts("[vm] probing unmapped address 0\n");
    __asm__ volatile ("ld zero, 0(zero)" ::: "memory");
    panic_at(__FILE__, __LINE__, "unmapped load returned");
#endif
```

这条测试指令故意从虚拟地址零发起读取。即使目标寄存器是 `zero`，处理器也会执行加载并检查地址权限。触发缺页后，第四章的处理程序会打印 `scause`、`sepc` 和 `stval`，然后停止演示。这里的缺页只用于验证映射边界，按需调页在后续章节实现。 [RISC-V 非特权 ISA 的加载指令规则](https://docs.riscv.org/reference/isa/unpriv/rv32.html)

在 `source/Makefile` 顶部可覆盖变量处加入 `VM_FAULT_TEST ?= 0`，在 `OBJECTS` 末尾追加 `$(BUILD)/page.o $(BUILD)/vm.o`。给 `main.o` 的依赖追加 `mm/page.h mm/vm.h`（放在 `| $(BUILD)` 前），给它的编译配方追加 `-DCORTEX_VM_FAULT_TEST=$(VM_FAULT_TEST)`（放在 `-c` 前）。保持第四章的 CPU 参数和第三章的断言测试参数，再加入：

```makefile
$(BUILD)/page.o: mm/page.c mm/page.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/vm.o: mm/vm.c mm/vm.h mm/page.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

<a id="verify-ch05"></a>

### 5.5　验收正常映射与预期缺页

**动手练习：** 改从别名写入的数值和对应的 `KASSERT`（一对 `0x434f5254`），不改页映射，确认两种地址仍观察到同一个新值。若写 `satp` 后串口消失，优先检查正在执行的指令、当前栈和 UART 的映射，能读 RAM 不代表对应地址可以取指。

在仓库根目录依次运行下面两条命令。每次看到结果后按 **Ctrl+A**、**X** 退出 QEMU，再运行下一条。两个目标用不同的构建目录，故障宏不会污染正常镜像。

```bash
make -C source BUILD=../build/ch05 qemu 2>&1 | tee evidence/ch05/serial-normal.log
make -C source BUILD=../build/ch05-fault VM_FAULT_TEST=1 qemu \
  2>&1 | tee evidence/ch05/serial-page-fault.log
```

| 检查项           | 通过标准                                                                                       | 优先排查                                                               |
| ---------------- | ---------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------- |
| 分配、回收、清零 | 日志出现 `[mm] page reuse and zeroing passed`                                                | 链接符号的对齐、物理池上下界、空闲链表和清零顺序                       |
| Sv39 正常启动    | 出现 `[vm] Sv39 enabled; alias read/write passed`，随后进入等待                              | 当前 PC、栈和 UART 的映射，根页表的物理页号，叶项权限与 `sfence.vma` |
| 虚拟地址零故障   | 故障镜像打印 `scause=0x000000000000000d`、`stval=0x0000000000000000`，随后进入已有的 panic | 独立构建目录、`medeleg[13]`、零地址对应的 PTE                        |

为记录分页切换，从项目根目录在一个终端运行 `make -C source BUILD=../build/ch05 qemu-gdb`，另一个终端运行 `gdb-multiarch -q build/ch05/kernel.elf`。在 GDB 里输入：

```gdb
set logging file evidence/ch05/gdb-sv39.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *vm_init
continue
p/x $satp
finish
p/x $satp
x/wx 0x40000000
detach
set logging enabled off
quit
```

进入 `vm_init` 时 `satp` 为 0。返回后，`satp` 最高四位应为 8，且 `0x40000000` 应读到 `0x434f5254`，这是通过别名写入后由恒等映射核对的值。调试输出保存在 `evidence/ch05/gdb-sv39.log`。退出 GDB 后，在运行 QEMU 的终端按 **Ctrl+A**、**X** 退出。

本章示例在 QEMU 10.2.1 上验证了两份镜像。正常镜像通过整页清零与别名读写测试，GDB 在切换后读到 Sv39 模式和 `0x434f5254`。故障镜像的读缺页原因码为 `0xd`，故障地址为零。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch06"></a>

## 第 6 章　第一个独立用户程序与 ABI v0 冻结

> **动手入口：** [本章源码](learn/06-user-mode/) · [手动验收](#verify-ch06) · 自动验收 `python3 scripts/learn.py verify 06`。先想一想：用户程序不能碰 UART，怎么打印？

第五章已经打开 Sv39。本章把一段独立链接的程序装进两张用户页，切到 U 态，再通过 `ecall` 返回 S 态打印字符和退出。完成后能够在 GDB 中看到异常来自 U 态，并读出系统调用的返回值。

### 6.1　冻结 ABI v0

```bash
mkdir -p source/abi source/user evidence/ch06
```

调用前把编号放入 `a7`、参数放入 `a0`，执行 `ecall`。能返回的调用通过 `a0` 返回结果，其他整数寄存器保持原值。调用号和返回值用下表约定，后续新增调用时保留这套编号及语义。

| 编号 | 调用        | `a0` 输入         | 结果                               |
| ---- | ----------- | ------------------- | ---------------------------------- |
| 1    | `putchar` | 字符，取低 8 位     | 输出成功后返回 0                   |
| 2    | `exit`    | 退出状态，取低 8 位 | 记录状态后停在内核，无返回         |
| 其他 | 未知调用    | 无                  | 返回有符号的 `-38`（`ENOSYS`） |

这版只有一个用户程序。退出后保留现场供检查，回收地址空间和调度下一个进程留给第 7 章。

**新增 `source/abi/syscall.h`**

```c
#ifndef CORTEX_ABI_SYSCALL_H
#define CORTEX_ABI_SYSCALL_H

#define ABI_SYS_PUTCHAR 1
#define ABI_SYS_EXIT 2
#define ABI_ENOSYS 38

#endif
```

### 6.2　独立构建用户 ELF

**新增 `source/user/hello.S`**

```asm
#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    sp, sp, -16
    li      t0, 0x5a
    sd      t0, 0(sp)

    li      a7, 127
    ecall
    li      t1, -ABI_ENOSYS
    bne     a0, t1, .Lfailed
    ld      t1, 0(sp)
    bne     t0, t1, .Lfailed
    addi    sp, sp, 16

    lla     s0, .Lmessage
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang
    .size _user_start, . - _user_start

    .section .rodata.user, "a", @progbits
.Lmessage:
    .asciz  "[user] hello; ABI v0 self-test passed\n"
```

程序先用调用号 127 验证 `-ENOSYS`，也用用户栈检查 `t0` 能跨系统调用保留下来。随后逐字输出消息。中途验证失败会以状态 1 退出。

**新增 `source/user/user.ld`**

```ld
OUTPUT_ARCH(riscv)
ENTRY(_user_start)

SECTIONS {
    . = 0x20000000;

    .text : {
        KEEP(*(.text.user))
        *(.rodata .rodata.*)
    }

    ASSERT(ADDR(.text) == _user_start, "user entry must start the image")
    ASSERT(SIZEOF(.text) <= 4096, "user image exceeds one page")
}
```

**新增 `source/kernel/user_image.S`**

```asm
    .section .rodata.user, "a", @progbits
    .globl user_image_start
    .globl user_image_end
user_image_start:
    .incbin USER_IMAGE
user_image_end:
```

构建顺序为 `hello.S → user.elf → user.bin → user_image.o → kernel.elf`。用户代码独立链接，有自己的入口地址。内核先把独立 ELF 的 `.text` 提取为平坦镜像，再把镜像作为只读字节嵌入。这样能先验证 U 态执行和 ABI，通用 ELF 装载留到后续章节。

### 6.3　建立用户代码、栈和保护页

| 用户虚拟地址              | 用途                              | 页表权限      |
| ------------------------- | --------------------------------- | ------------- |
| `0x20000000` 起的 4 KiB | 用户代码和只读字符串              | `U + R + X` |
| `0x20001000` 起的 4 KiB | 栈下方的保护页                    | 保持未映射    |
| `0x20002000` 起的 4 KiB | 用户栈，初始栈顶为 `0x20003000` | `U + R + W` |

在 `source/mm/vm.h` 中加入声明 `void vm_map_user_page(unsigned long va, void *pa, int executable);`。修改 `source/mm/vm.c`：

1. 在 PTE 枚举中加入 `PTE_U = 1u << 4,`。
2. 在 `extern char __kernel_rw_start[];` 后加入 `static unsigned long *active_root;`。
3. 在 `vm_init` 的 `KASSERT(actual == satp);` 后加入 `active_root = root;`。
4. 在文件末尾加入下面的映射函数。现有内核、UART 和测试别名映射仍保持原来的权限。

```c
void vm_map_user_page(unsigned long va, void *pa, int executable)
{
    KASSERT(active_root != 0);
    KASSERT(va >= PAGE_SIZE && va < (1ul << 38));
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(active_root, va, (unsigned long)pa, perm);
    __asm__ volatile ("sfence.vma zero, zero" ::: "memory");
}
```

**新增 `source/kernel/user.h`**

```c
#ifndef CORTEX_KERNEL_USER_H
#define CORTEX_KERNEL_USER_H

struct trap_frame;

_Noreturn void user_run(void);
void user_syscall(struct trap_frame *frame);

#endif
```

**新增 `source/kernel/user.c`**

```c
#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

#define USER_TEXT_VA  0x20000000ul
#define USER_STACK_VA 0x20002000ul

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top);

_Noreturn void user_run(void)
{
    unsigned char *text = page_alloc();
    void *stack = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;

    KASSERT(text != 0 && stack != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);
    for (unsigned long i = 0; i < size; ++i) {
        text[i] = user_image_start[i];
    }

    vm_map_user_page(USER_TEXT_VA, text, 1);
    vm_map_user_page(USER_STACK_VA, stack, 0);
    __asm__ volatile ("fence.i" ::: "memory");

    uart_puts("[user] entering U-mode\n");
    user_enter(USER_TEXT_VA, USER_STACK_VA + PAGE_SIZE);
}

void user_syscall(struct trap_frame *frame)
{
    static const char hex[] = "0123456789abcdef";
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return;

    case ABI_SYS_EXIT:
        uart_puts("[user] exit status=0x");
        uart_putc(hex[value >> 4]);
        uart_putc(hex[value & 0xfu]);
        uart_puts("\n");
        for (;;) {
            __asm__ volatile ("wfi");
        }

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return;
    }
}
```

内核通过物理页的恒等映射写入代码，再用 `fence.i` 同步本 hart 后续的取指。用户程序只能通过具备 `U` 位的映射访问自己的代码和栈；UART 仍由 S 态处理。

### 6.4　切换特权级并让陷阱回到内核栈

在 `source/boot/mstart.S` 写入 `medeleg` 的掩码中增加 `(1 << 8)`，保留原有 S 态 `ecall` 和缺页委托。用以下内容替换 `source/kernel/trap.h`：

```c
#ifndef CORTEX_KERNEL_TRAP_H
#define CORTEX_KERNEL_TRAP_H

#include <stddef.h>

struct trap_frame {
    unsigned long ra;
    unsigned long t[7];
    unsigned long a[8];
    unsigned long user_sp;
    unsigned long from_user;
};

_Static_assert(offsetof(struct trap_frame, a) == 64, "a0 offset");
_Static_assert(offsetof(struct trap_frame, user_sp) == 128, "user sp offset");
_Static_assert(offsetof(struct trap_frame, from_user) == 136, "origin offset");
_Static_assert(sizeof(struct trap_frame) == 144, "trap frame size");

void trap_init(void);
void trap_self_test(void);
void timer_demo_start(void);
unsigned int timer_demo_ticks(void);

#endif
```

用下方完整内容替换 `source/kernel/trap_entry.S`。进入 U 态前，`sscratch` 存内核栈指针。陷阱进入后先交换 `sp` 与 `sscratch`，因此在接触栈内存前已经切回内核栈。S 态执行期间保持 `sscratch=0`，S 态陷阱会把第一次交换立即撤回，再使用原栈。

```asm
    .section .text, "ax", @progbits
    .balign 4
    .globl s_trap_entry
    .type s_trap_entry, @function
s_trap_entry:
    csrrw   sp, sscratch, sp
    bnez    sp, .Lfrom_user
    csrrw   sp, sscratch, sp
    addi    sp, sp, -144
    sd      t0,   8(sp)
    sd      zero, 128(sp)
    sd      zero, 136(sp)
    j       .Lsave

.Lfrom_user:
    addi    sp, sp, -144
    sd      t0,   8(sp)
    csrr    t0, sscratch
    sd      t0, 128(sp)
    li      t0, 1
    sd      t0, 136(sp)
    csrw    sscratch, zero

.Lsave:
    sd      ra,   0(sp)
    sd      t1,  16(sp)
    sd      t2,  24(sp)
    sd      t3,  32(sp)
    sd      t4,  40(sp)
    sd      t5,  48(sp)
    sd      t6,  56(sp)
    sd      a0,  64(sp)
    sd      a1,  72(sp)
    sd      a2,  80(sp)
    sd      a3,  88(sp)
    sd      a4,  96(sp)
    sd      a5, 104(sp)
    sd      a6, 112(sp)
    sd      a7, 120(sp)

    mv      a0, sp
    call    s_trap_dispatch

    ld      ra,   0(sp)
    ld      t1,  16(sp)
    ld      t2,  24(sp)
    ld      t3,  32(sp)
    ld      t4,  40(sp)
    ld      t5,  48(sp)
    ld      t6,  56(sp)
    ld      a0,  64(sp)
    ld      a1,  72(sp)
    ld      a2,  80(sp)
    ld      a3,  88(sp)
    ld      a4,  96(sp)
    ld      a5, 104(sp)
    ld      a6, 112(sp)
    ld      a7, 120(sp)
    ld      t0, 136(sp)
    beqz    t0, .Lreturn_supervisor

    ld      t0, 128(sp)
    csrw    sscratch, t0
    ld      t0,   8(sp)
    addi    sp, sp, 144
    csrrw   sp, sscratch, sp
    sret

.Lreturn_supervisor:
    ld      t0,   8(sp)
    addi    sp, sp, 144
    sret
    .size s_trap_entry, . - s_trap_entry

    .globl user_enter
    .type user_enter, @function
user_enter:
    csrci   sstatus, 2
    csrw    sepc, a0
    li      t0, ((1 << 8) | (1 << 5))
    csrc    sstatus, t0
    csrw    sscratch, sp
    mv      sp, a1

    .irp reg, ra,gp,tp,t0,t1,t2,t3,t4,t5,t6,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,a0,a1,a2,a3,a4,a5,a6,a7
    li      \reg, 0
    .endr
    sret
    .size user_enter, . - user_enter
```

`user_enter` 设置用户入口，清除 `sstatus.SPP` 后执行 `sret`，并清除传给用户的旧整数寄存器内容，保留刚设置的用户栈指针。返回型调用在陷阱帧中写入 `a0`，恢复寄存器后交换回用户栈，继续执行 `ecall` 之后的指令。 [RISC-V S 态架构规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

在 `source/kernel/trap.c` 中加入 `#include "user.h"`，在 `trap_init` 的第一行加入 `__asm__ volatile ("csrw sscratch, zero" ::: "memory");`，在原因码枚举中加入 `CAUSE_U_ECALL = 8,`，并把分发函数的签名改成 `void s_trap_dispatch(struct trap_frame *frame)`。在原有 S 态 `ecall` 分支之前加入下面的分支，保留原先的定时器和缺页处理。

```c
    if (cause == CAUSE_U_ECALL && frame->from_user != 0) {
        __asm__ volatile ("csrw sepc, %0" :: "r"(pc + 4) : "memory");
        user_syscall(frame);
        return;
    }
```

在 `source/kernel/main.c` 中加入 `#include "user.h"`。保留第五章的故障镜像分支，把最后的等待循环和它之前的 `[boot] assertions passed; entering idle` 输出替换为一次 `user_run();`。

### 6.5　接入构建并验收

在 `source/Makefile` 增加 `OBJCOPY := $(CROSS_COMPILE)objcopy`，把 `-march=rv64imac_zicsr` 改为 `-march=rv64imac_zicsr_zifencei`。在 `OBJECTS` 末尾追加 `$(BUILD)/user.o $(BUILD)/user_image.o`，给 `main.o` 和 `trap.o` 的依赖列表加上 `kernel/user.h`。加入以下规则，配方行以 Tab 开头。

```makefile
$(BUILD)/hello.o: user/hello.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/user.elf: $(BUILD)/hello.o user/user.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/user.ld $< -o $@

$(BUILD)/user.bin: $(BUILD)/user.elf
	$(OBJCOPY) -O binary --only-section=.text $< $@

$(BUILD)/user_image.o: kernel/user_image.S $(BUILD)/user.bin
	$(CC) $(ARCH_FLAGS) -DUSER_IMAGE='"$(BUILD)/user.bin"' -c $< -o $@

$(BUILD)/user.o: kernel/user.c kernel/user.h kernel/trap.h kernel/panic.h \
                 abi/syscall.h drivers/uart.h mm/page.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

<a id="verify-ch06"></a>

**动手练习：** 在汇编的消息中追加 `\n[user] my first program`，保留原通过行及换行。用新目录重建，验证退出前两行都出现。

先保存用户 ELF 的入口和装载信息，再运行 QEMU。看到退出状态后用 **Ctrl+A**、**X** 结束本轮。

```bash
make -C source BUILD=../build/ch06 all
riscv64-linux-gnu-readelf -h -lW build/ch06/user.elf > evidence/ch06/user-elf.log
make -C source BUILD=../build/ch06 qemu 2>&1 | tee evidence/ch06/serial.log
```

```text
[user] entering U-mode
[user] hello; ABI v0 self-test passed
[user] exit status=0x00
```

为验证第一次系统调用，在一个终端运行 `make -C source BUILD=../build/ch06 qemu-gdb`，在另一个终端运行 `gdb-multiarch -q build/ch06/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch06/gdb-user-abi.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8
continue
p/x $scause
p/x ($sstatus & 0x100)
p/x $a7
info registers sp
p/x $sepc
set $return_pc = $sepc + 4
hbreak *$return_pc
continue
p/x $a0
detach
set logging enabled off
quit
```

| 检查项        | 通过标准                                                       | 优先排查                                          |
| ------------- | -------------------------------------------------------------- | ------------------------------------------------- |
| 用户 ELF      | ELF 入口为 `0x20000000`                                      | `user.ld` 与 `USER_TEXT_VA` 是否一致          |
| 首次 U 态调用 | `scause=8`、`SPP=0`、`a7=0x7f`，分发时 `sp` 位于内核栈 | `medeleg[8]`、`user_enter`、`sscratch` 交换 |
| 未知调用返回  | 回到用户地址后，`a0=0xffffffffffffffda`                      | `sepc + 4`、陷阱帧 `a0` 偏移与汇编恢复顺序    |
| 完整串口流程  | 用户消息出现且退出状态为 `0x00`                              | 用户页的 `U/R/W/X` 权限、镜像复制和 `fence.i` |

GDB 脱离后，让 QEMU 继续到打印退出状态，随后退出。上述操作从内核 ELF 读取调试符号，停在 S 态分发器时，直接读用户页可能被页权限挡住。这里读取 `sepc`，用户指令与地址通过 `riscv64-linux-gnu-objdump -d build/ch06/user.elf` 对照。

本章示例实测的用户 ELF 入口是 `0x20000000`。GDB 读到 `scause=8`、`SPP=0`，并在返回用户态后读到 `a0=0xffffffffffffffda`。串口输出用户消息与退出状态 `0x00`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

# 第三篇　进程、线程、调度与同步

<a id="lab-ch07"></a>

## 第 7 章　地址空间、进程与上下文切换

> **动手入口：** [本章源码](learn/07-processes/) · [手动验收](#verify-ch07) · 自动验收 `python3 scripts/learn.py verify 07`。先想一想：A 和 B 写着同一个虚拟栈地址，就真在用同一页吗？

第六章只能启动一次用户程序。本章让同一个 ELF 分别运行在进程 A 和进程 B 的地址空间中。两个进程使用相同的虚拟入口与栈顶，各自拥有不同的物理页。每次主动调用 `yield`，内核保存当前进程的寄存器和返回地址，再恢复下一个进程。

### 7.1　定义本章边界

```bash
mkdir -p evidence/ch07
```

| 对象     | 本章保存的内容                                           |
| -------- | -------------------------------------------------------- |
| 进程     | 编号、状态、根页表、用户寄存器和继续执行的 PC            |
| 地址空间 | 私有的根页表、用户代码及栈，共用内核映射                 |
| 调度     | 单 hart，`yield` 主动让出，`exit` 交给下一个就绪进程 |

本章切换的是**用户执行上下文和根页表**。调度在同一个 S 态内核栈上完成，内核调用链不会挂起。第 9 章会在 hart 0 的用户态陷阱返回路径上加入时钟抢占，但仍不为每条线程分配独立内核栈，不保存或恢复可挂起的 S 态调用上下文；这两项不在本书实现范围内。

### 7.2　给每个进程建立并回收独立页表

沿用第六章的虚拟地址。UART `0x10000000` 和用户代码 `0x20000000` 同属根页表第 0 项，却位于不同的次级表项。创建进程时复制根表，也复制根表第 0 项指向的第 1 级页表。UART 的第 0 级表仍共享，用户代码和栈使用自己的第 0 级表。内核在不同根表下都能访问当前的内核栈与设备。

在 `source/mm/vm.h` 中把旧的 `vm_map_user_page` 声明替换为下列布局常量与接口。保留 `vm_init`。

```c
#define USER_TEXT_VA  0x20000000ul
#define USER_STACK_VA 0x20002000ul

unsigned long *vm_space_create(void);
void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable);
void vm_space_destroy(unsigned long *root);
void vm_activate(unsigned long *root);
```

在 `source/mm/vm.c` 的 `active_root` 声明旁加入 `static unsigned long *kernel_root;`。在 `vm_init` 设置 `active_root = root;` 后加入 `kernel_root = root;`。用下面的实现替换旧的 `vm_map_user_page` 函数。

```c
static void copy_table(unsigned long *dest, const unsigned long *source)
{
    for (unsigned int i = 0; i < 512; ++i) {
        dest[i] = source[i];
    }
}

unsigned long *vm_space_create(void)
{
    KASSERT(kernel_root != 0);
    KASSERT((kernel_root[0] & PTE_V) != 0);

    unsigned long *root = new_table();
    unsigned long *low = new_table();
    copy_table(root, kernel_root);
    copy_table(low, (const unsigned long *)pa_from_pte(kernel_root[0]));
    root[0] = pte_from_pa((unsigned long)low) | PTE_V;
    return root;
}

void vm_space_map_user(unsigned long *root, unsigned long va, void *pa,
                       int executable)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);
    KASSERT(va == USER_TEXT_VA || va == USER_STACK_VA);
    KASSERT((unsigned long)pa >= RAM_BASE && (unsigned long)pa < RAM_LIMIT);

    unsigned long perm = PTE_U | PTE_R | (executable ? PTE_X : PTE_W);
    map_page(root, va, (unsigned long)pa, perm);
}

void vm_activate(unsigned long *root)
{
    if (root == 0) {
        root = kernel_root;
    }
    KASSERT(root != 0);

    unsigned long satp = SATP_SV39 | ((unsigned long)root >> 12);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(satp) : "memory");
    active_root = root;
}

void vm_space_destroy(unsigned long *root)
{
    KASSERT(root != 0 && root != kernel_root && root != active_root);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned int slot = (USER_TEXT_VA >> 21) & 0x1ffu;
    KASSERT((low[slot] & PTE_V) != 0);
    unsigned long *leaves = (unsigned long *)pa_from_pte(low[slot]);
    unsigned int released = 0;

    for (unsigned int i = 0; i < 512; ++i) {
        if ((leaves[i] & PTE_V) != 0) {
            KASSERT((leaves[i] & PTE_U) != 0);
            page_free((void *)pa_from_pte(leaves[i]));
            ++released;
        }
    }

    KASSERT(released == 2);
    page_free(leaves);
    page_free(low);
    page_free(root);
}
```

两个地址空间都使用 ASID 0，切换 `satp` 后执行本 hart 的 `sfence.vma`，清掉旧地址空间的转换缓存。退出先切换到内核根表，再回收进程私有的两张用户页和三级页表中属于该进程的三个页表页。共享的 UART 与内核页表节点继续保留。 [RISC-V S 态地址转换规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

### 7.3　把陷阱帧扩展为完整的用户整数上下文

第六章只需在原用户程序内返回，C 调用约定会保存 `s0–s11`。本章可能改为恢复另一个进程，因此也要把这些寄存器和 `gp`、`tp` 写入进程的陷阱帧。

在 `source/kernel/trap.h` 的结构体 `from_user` 后加入：

```c
    unsigned long s[12];
    unsigned long gp;
    unsigned long tp;
```

把原来的大小断言替换为：

```c
_Static_assert(offsetof(struct trap_frame, s) == 144, "s0 offset");
_Static_assert(offsetof(struct trap_frame, gp) == 240, "gp offset");
_Static_assert(offsetof(struct trap_frame, tp) == 248, "tp offset");
_Static_assert(sizeof(struct trap_frame) == 256, "trap frame size");
```

在 `source/kernel/trap_entry.S` 中，将两处陷阱入口的 `addi sp, sp, -144` 改为 `-256`，两处返回的 `addi sp, sp, 144` 改为 `256`。原来的成员偏移保持原值。在保存 `a7` 后、给 C 分发函数设置 `a0` 前插入：

```asm
    sd      s0,  144(sp)
    sd      s1,  152(sp)
    sd      s2,  160(sp)
    sd      s3,  168(sp)
    sd      s4,  176(sp)
    sd      s5,  184(sp)
    sd      s6,  192(sp)
    sd      s7,  200(sp)
    sd      s8,  208(sp)
    sd      s9,  216(sp)
    sd      s10, 224(sp)
    sd      s11, 232(sp)
    sd      gp,  240(sp)
    sd      tp,  248(sp)
```

紧接着在恢复 `a7` 后、读取 `136(sp)` 判断返回方向之前插入：

```asm
    ld      s0,  144(sp)
    ld      s1,  152(sp)
    ld      s2,  160(sp)
    ld      s3,  168(sp)
    ld      s4,  176(sp)
    ld      s5,  184(sp)
    ld      s6,  192(sp)
    ld      s7,  200(sp)
    ld      s8,  208(sp)
    ld      s9,  216(sp)
    ld      s10, 224(sp)
    ld      s11, 232(sp)
    ld      gp,  240(sp)
    ld      tp,  248(sp)
```

给 `user_enter` 增加第三个参数作为进程编号。在它的 `mv sp, a1` 之后加入 `mv a0, a2`，并从后面的 `.irp` 清零列表中移除 `a0`，继续清零其他列出的寄存器。

### 7.4　实现两个进程的主动切换

在 `source/abi/syscall.h` 里加入 `#define ABI_SYS_YIELD 3`。调用参数为空，进程恢复后返回 0。第六章已有的编号、语义及 `-ENOSYS` 返回值保持兼容。

在 `source/kernel/user.h` 中用下面的声明替换旧的 `user_syscall` 声明。入参 `next_pc` 是原进程 `ecall` 的下一条指令，返回值是实际应恢复的进程的 PC。

```c
unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc);
```

在 `source/kernel/trap.c` 中，把 `CAUSE_U_ECALL` 分支完整替换为：

```c
    if (cause == CAUSE_U_ECALL && frame->from_user != 0) {
        unsigned long resume_pc = user_syscall(frame, pc + 4);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }
```

用下面的完整内容替换 `source/kernel/user.c`。调度只发生在 `yield` 或 `exit`，第三章至第五章的启动自检入口照旧。

```c
#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { PROCESS_COUNT = 2 };
enum process_state { READY, RUNNING, EXITED };

struct process {
    struct trap_frame frame;
    unsigned long pc;
    unsigned long *root;
    unsigned int id;
    enum process_state state;
};

static struct process processes[PROCESS_COUNT];
static struct process *current;

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top,
                                 unsigned long id);

static void setup(struct process *process, unsigned int id)
{
    unsigned char *code = page_alloc();
    void *stack = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;
    KASSERT(code != 0 && stack != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);

    for (unsigned long i = 0; i < size; ++i) {
        code[i] = user_image_start[i];
    }

    process->root = vm_space_create();
    vm_space_map_user(process->root, USER_TEXT_VA, code, 1);
    vm_space_map_user(process->root, USER_STACK_VA, stack, 0);
    process->pc = USER_TEXT_VA;
    process->frame.a[0] = id;
    process->frame.user_sp = USER_STACK_VA + PAGE_SIZE;
    process->frame.from_user = 1;
    process->id = id;
    process->state = READY;
}

static void copy_frame(struct trap_frame *destination,
                       const struct trap_frame *source)
{
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;

    for (unsigned long i = 0; i < sizeof(*source); ++i) {
        out[i] = in[i];
    }
}

static struct process *pick_next(void)
{
    for (unsigned int distance = 1; distance <= PROCESS_COUNT; ++distance) {
        struct process *candidate =
            &processes[(current->id + distance) % PROCESS_COUNT];
        if (candidate->state == READY) {
            return candidate;
        }
    }
    return 0;
}

static unsigned long resume(struct trap_frame *frame, struct process *next)
{
    KASSERT(next != 0);
    current = next;
    next->state = RUNNING;
    vm_activate(next->root);
    copy_frame(frame, &next->frame);
    return next->pc;
}

static unsigned long finish(struct trap_frame *frame, unsigned int status)
{
    static const char hex[] = "0123456789abcdef";

    uart_puts("[proc] exit ");
    uart_putc((char)('A' + current->id));
    uart_puts(" status=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 0xfu]);
    uart_puts("\n");

    unsigned long *released = current->root;
    current->state = EXITED;
    vm_activate(0);
    vm_space_destroy(released);
    current->root = 0;

    struct process *next = pick_next();
    if (next != 0) {
        return resume(frame, next);
    }

    void *probe = page_alloc();
    KASSERT(probe == released);
    page_free(probe);
    uart_puts("[proc] both address spaces reclaimed\n");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

_Noreturn void user_run(void)
{
    for (unsigned int id = 0; id < PROCESS_COUNT; ++id) {
        setup(&processes[id], id);
    }
    __asm__ volatile ("fence.i" ::: "memory");

    current = &processes[0];
    current->state = RUNNING;
    vm_activate(current->root);
    uart_puts("[proc] two address spaces ready\n");
    user_enter(current->pc, current->frame.user_sp, current->id);
}

unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc)
{
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return next_pc;

    case ABI_SYS_YIELD:
        frame->a[0] = 0;
        copy_frame(&current->frame, frame);
        current->pc = next_pc;
        current->state = READY;
        return resume(frame, pick_next());

    case ABI_SYS_EXIT:
        return finish(frame, value);

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return next_pc;
    }
}
```

第一次进入进程 A 用 `user_enter`。第一次切到 B 时，陷阱返回会使用 B 创建时准备好的寄存器和入口。两个进程都运行过之后，同一条返回路径恢复各自保存的 PC 和栈。退出回收完成后，分配器应立即复用最后归还的根页表页，这里用一次分配和归还验证它已经回到空闲链表。

### 7.5　用同一个用户程序验证上下文隔离

把 `source/user/hello.S` 替换为下面的代码。每个进程在相同的栈虚拟地址存入自己的字母，恢复后读取并核对；轮次保存在 `s1`。如果栈错误共享，或切换没有恢复 `s0`、`s1`，串口顺序或退出状态就会异常。

```asm
#include "../abi/syscall.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s1, '1'
    addi    sp, sp, -16
    sd      s0, 0(sp)

.Lround:
    mv      a0, s0
    jal     ra, .Lputchar
    mv      a0, s1
    jal     ra, .Lputchar
    li      a0, 10
    jal     ra, .Lputchar

    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed

    addi    s1, s1, 1
    li      t0, '3'
    blt     s1, t0, .Lround

    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lputchar:
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

<a id="verify-ch07"></a>

### 7.6　记录串口与 GDB 验收

**动手练习：** 记录两对值并解释为什么虚拟栈地址相同并不破坏隔离。预期 `satp` 不同、保存的用户栈地址相同。某进程反复打印第一行时检查保存的让出 PC 是否前进；若 B 打印了 A 的标签，检查两份现场和初始参数。

沿用第六章的构建入口。看到最后一行后按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch07 qemu 2>&1 | tee evidence/ch07/serial.log
```

```text
[proc] two address spaces ready
A1
B1
A2
B2
[proc] exit A status=0x00
[proc] exit B status=0x00
[proc] both address spaces reclaimed
```

另开两个终端，分别运行 `make -C source BUILD=../build/ch07 qemu-gdb` 和 `gdb-multiarch -q build/ch07/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch07/gdb-switch.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p/x ((struct trap_frame *)$a0)->s[0]
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p/x ((struct trap_frame *)$a0)->s[0]
detach
set logging enabled off
quit
```

两次停点都对应 `yield`，用户栈指针应都是 `0x20002ff0`，两个 `satp` 的根页表物理页号应不同，保存的 `s0` 应依次为 `0x41`（A）和 `0x42`（B）。脱离 GDB 后，等 QEMU 打印剩余的退出与回收消息，再退出。

| 检查项   | 通过标准                                             | 优先排查                                                            |
| -------- | ---------------------------------------------------- | ------------------------------------------------------------------- |
| 地址空间 | GDB 的两次 `satp` 不同，但用户栈地址相同           | 根表及第 1 级表是否确实复制，`vm_activate` 是否写入并刷新地址转换 |
| 上下文   | 串口依次打印 `A1 B1 A2 B2`，两个进程退出状态均为零 | `sepc`、`a0`、用户栈指针以及 `s0–s11` 的保存和恢复           |
| 回收     | 最后输出 `[proc] both address spaces reclaimed`    | 是否先切离旧根表，是否只释放进程私有页                              |

本章示例在 QEMU 10.2.1 上实测输出了 `A1 → B1 → A2 → B2`，两进程均以 `0x00` 退出。GDB 在两次让出时读到了不同的 `satp`，两个用户栈指针同为 `0x20002ff0`，保存的 `s0` 分别为 `0x41` 与 `0x42`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch08"></a>

## 第 8 章　共享地址空间线程与引用计数

> **动手入口：** [本章源码](learn/08-threads/) · [手动验收](#verify-ch08) · 自动验收 `python3 scripts/learn.py verify 08`。先想一想：共享根页表，但不共享现场，会发生什么？

第七章的两个进程各有一张根页表。本章让两个用户线程共享**同一张根页表和同一份数据**，同时保留各自的用户栈、寄存器和返回地址。线程 A 先退出，线程 B 必须还能继续使用共享数据。只有最后一个线程退出时，内核才回收共享地址空间。

### 8.1　确定共享范围

```bash
mkdir -p evidence/ch08
```

| 对象                         | 归属                   | 释放时机                   |
| ---------------------------- | ---------------------- | -------------------------- |
| 根页表、用户代码、共享数据页 | 两个线程共享的地址空间 | 最后一个线程退出           |
| 用户栈页                     | 各线程自己的栈         | 对应线程退出               |
| 寄存器、用户 SP 和恢复 PC    | 各线程自己的上下文     | 退出后该上下文不再参与调度 |

本章由内核在启动时创建两个线程，继续沿用 ABI v0 已有的 `putchar`、`yield` 和 `exit`。调度仍是单 hart、主动让出，共享计数的读写中间没有系统调用。第 9 章引入抢占和多 hart 后，再处理并行访问。

### 8.2　把虚拟地址约定放到共享头文件

**新增 `source/abi/user_layout.h`**

```c
#ifndef CORTEX_ABI_USER_LAYOUT_H
#define CORTEX_ABI_USER_LAYOUT_H

#define USER_TEXT_VA     0x20000000
#define USER_STACK_A_VA  0x20002000
#define USER_SHARED_VA   0x20004000
#define USER_STACK_B_VA  0x20006000

#endif
```

代码页可读可执行，共享数据页与两个栈页可读可写。两个栈的正下方分别是未映射的 `0x20001000` 和 `0x20005000`。**两个线程可以访问同一地址空间内的所有用户映射**，各自使用栈只是为了保留独立的调用现场。

在 `source/mm/vm.h` 中删掉旧的 `USER_TEXT_VA`、`USER_STACK_VA` 定义，改为 `#include "../abi/user_layout.h"`。在 `vm_space_map_user` 声明之后加入：

```c
void vm_space_unmap_stack(unsigned long *root, unsigned long va);
```

在 `source/mm/vm.c` 的 `vm_space_map_user` 中，用下面两条断言替换原来的虚拟地址断言。保留其余地址检查和 `map_page` 调用。

```c
    KASSERT(va == USER_TEXT_VA || va == USER_SHARED_VA ||
            va == USER_STACK_A_VA || va == USER_STACK_B_VA);
    KASSERT((executable != 0) == (va == USER_TEXT_VA));
```

在 `vm_space_destroy` 之前加入栈页撤销函数。该函数处理本章位于同一低地址第 0 级页表中的两个栈。

```c
void vm_space_unmap_stack(unsigned long *root, unsigned long va)
{
    KASSERT(root != 0 && root != kernel_root);
    KASSERT(va == USER_STACK_A_VA || va == USER_STACK_B_VA);

    unsigned long *low = (unsigned long *)pa_from_pte(root[0]);
    unsigned long branch = low[(va >> 21) & 0x1ffu];
    KASSERT((branch & PTE_V) != 0);

    unsigned long *leaves = (unsigned long *)pa_from_pte(branch);
    unsigned long *leaf = &leaves[(va >> 12) & 0x1ffu];
    unsigned long entry = *leaf;
    KASSERT((entry & (PTE_V | PTE_U | PTE_W)) == (PTE_V | PTE_U | PTE_W));

    *leaf = 0;
    if (root == active_root) {
        __asm__ volatile ("sfence.vma %0, zero" :: "r"(va) : "memory");
    }
    page_free((void *)pa_from_pte(entry));
}
```

撤销当前地址空间里的栈映射时，先清 PTE，再刷新该虚拟地址的转换，最后归还物理页。地址空间暂未激活时，下一次 `vm_activate` 会执行全量刷新。保留第七章 `vm_space_destroy` 中的 `released == 2` 检查。现在它对应最后剩下的代码页和共享数据页，两个栈必须已经分别归还。 [RISC-V S 态地址转换规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html)

### 8.3　线程持有地址空间引用

用以下内容替换 `source/kernel/user.c`。一个 `address_space` 拥有根页表，每个线程完成栈和上下文初始化后持有一个引用。退出时先撤销自己的栈页，再归还引用。只有引用计数归零的那次退出会切回内核页表并销毁共享页表。

```c
#include "user.h"
#include "trap.h"
#include "panic.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { THREAD_COUNT = 2 };
enum thread_state { READY, RUNNING, EXITED };

struct address_space {
    unsigned long *root;
    unsigned int refs;
};

struct thread {
    struct trap_frame frame;
    unsigned long pc;
    unsigned long stack_va;
    struct address_space *space;
    unsigned int id;
    enum thread_state state;
};

static struct address_space shared_space;
static struct thread threads[THREAD_COUNT];
static struct thread *current;

extern const unsigned char user_image_start[];
extern const unsigned char user_image_end[];
extern _Noreturn void user_enter(unsigned long entry, unsigned long stack_top,
                                 unsigned long id);

static void space_init(struct address_space *space)
{
    unsigned char *code = page_alloc();
    void *data = page_alloc();
    unsigned long size = (unsigned long)user_image_end -
                         (unsigned long)user_image_start;
    KASSERT(code != 0 && data != 0);
    KASSERT(size > 0 && size <= PAGE_SIZE);

    for (unsigned long i = 0; i < size; ++i) {
        code[i] = user_image_start[i];
    }

    space->root = vm_space_create();
    vm_space_map_user(space->root, USER_TEXT_VA, code, 1);
    vm_space_map_user(space->root, USER_SHARED_VA, data, 0);
}

static void thread_init(struct thread *thread, struct address_space *space,
                        unsigned int id, unsigned long stack_va)
{
    void *stack = page_alloc();
    KASSERT(stack != 0 && space->root != 0);
    KASSERT(space->refs < THREAD_COUNT);
    vm_space_map_user(space->root, stack_va, stack, 0);

    thread->pc = USER_TEXT_VA;
    thread->stack_va = stack_va;
    thread->frame.a[0] = id;
    thread->frame.user_sp = stack_va + PAGE_SIZE;
    thread->frame.from_user = 1;
    thread->id = id;
    thread->space = space;
    thread->state = READY;
    ++space->refs;
}

static unsigned int space_put(struct address_space *space)
{
    KASSERT(space->root != 0 && space->refs > 0);
    --space->refs;

    if (space->refs == 0) {
        unsigned long *released = space->root;
        vm_activate(0);
        vm_space_destroy(released);
        space->root = 0;

        void *probe = page_alloc();
        KASSERT(probe == released);
        page_free(probe);
    }
    return space->refs;
}

static void copy_frame(struct trap_frame *destination,
                       const struct trap_frame *source)
{
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;

    for (unsigned long i = 0; i < sizeof(*source); ++i) {
        out[i] = in[i];
    }
}

static struct thread *pick_next(void)
{
    for (unsigned int distance = 1; distance <= THREAD_COUNT; ++distance) {
        struct thread *candidate =
            &threads[(current->id + distance) % THREAD_COUNT];
        if (candidate->state == READY) {
            return candidate;
        }
    }
    return 0;
}

static unsigned long resume(struct trap_frame *frame, struct thread *next)
{
    KASSERT(next != 0 && next->space != 0);

    current = next;
    next->state = RUNNING;
    vm_activate(next->space->root);
    copy_frame(frame, &next->frame);
    return next->pc;
}

static unsigned long finish(struct trap_frame *frame, unsigned int status)
{
    static const char hex[] = "0123456789abcdef";
    struct address_space *space = current->space;
    KASSERT(space != 0);

    current->state = EXITED;
    vm_space_unmap_stack(space->root, current->stack_va);
    current->space = 0;
    unsigned int remaining = space_put(space);

    uart_puts("[thread] exit ");
    uart_putc((char)('A' + current->id));
    uart_puts(" status=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 0xfu]);
    uart_puts(" refs=");
    uart_putc((char)('0' + remaining));
    uart_puts("\n");

    struct thread *next = pick_next();
    if (next != 0) {
        return resume(frame, next);
    }

    KASSERT(shared_space.refs == 0 && shared_space.root == 0);
    uart_puts("[thread] shared address space reclaimed\n");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

_Noreturn void user_run(void)
{
    space_init(&shared_space);
    thread_init(&threads[0], &shared_space, 0, USER_STACK_A_VA);
    thread_init(&threads[1], &shared_space, 1, USER_STACK_B_VA);
    KASSERT(shared_space.refs == THREAD_COUNT);
    __asm__ volatile ("fence.i" ::: "memory");

    current = &threads[0];
    current->state = RUNNING;
    vm_activate(current->space->root);
    uart_puts("[thread] shared address space ready; refs=2\n");
    user_enter(current->pc, current->frame.user_sp, current->id);
}

unsigned long user_syscall(struct trap_frame *frame, unsigned long next_pc)
{
    unsigned int value = frame->a[0] & 0xffu;

    switch (frame->a[7]) {
    case ABI_SYS_PUTCHAR:
        if (value == '\n') {
            uart_putc('\r');
        }
        uart_putc((char)value);
        frame->a[0] = 0;
        return next_pc;

    case ABI_SYS_YIELD:
        frame->a[0] = 0;
        copy_frame(&current->frame, frame);
        current->pc = next_pc;
        current->state = READY;
        return resume(frame, pick_next());

    case ABI_SYS_EXIT:
        return finish(frame, value);

    default:
        frame->a[0] = (unsigned long)-ABI_ENOSYS;
        return next_pc;
    }
}
```

`resume` 仍调用 `vm_activate`，但传入的根页表在两个线程间相同。真正发生切换的是已保存的 PC、SP 和整数寄存器。退出时使用的是从第六章起就有的内核栈交换，因而可以在 S 态撤销当前线程自己的用户栈。

### 8.4　让两个线程读写同一变量

用下面内容替换 `source/user/hello.S`。A 先把计数写成 1，B 看到 1 后写成 2。A 被恢复时看到 2，随后退出。B 在 A 已经退出后再次通过同一虚拟地址读取 2 并写成 3。两次让出之后，各线程还会检查自己栈里的字母。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    addi    sp, sp, -16
    sd      s0, 0(sp)
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      s3, 1
    jal     ra, .Lpublish
    jal     ra, .Lyield
    li      s3, 2
    jal     ra, .Lpublish
    j       .Lsuccess

.Lthread_a:
    li      s3, 0
    jal     ra, .Lpublish
    jal     ra, .Lyield
    ld      t0, 0(s2)
    li      t1, 2
    bne     t0, t1, .Lfailed

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lpublish:
    ld      t0, 0(s2)
    bne     t0, s3, .Lfailed
    addi    t0, t0, 1
    sd      t0, 0(s2)
    addi    s3, t0, '0'

    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s3
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret

.Lyield:
    li      a7, ABI_SYS_YIELD
    ecall
    bnez    a0, .Lfailed
    ld      t0, 0(sp)
    bne     t0, s0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

在 `source/Makefile` 中给 `vm.o`、`user.o` 和 `hello.o` 的依赖列表都加上 `abi/user_layout.h`，放在 `| $(BUILD)` 之前。其他构建规则沿用第七章。

<a id="verify-ch08"></a>

### 8.5　用串口与 GDB 验证共享和释放顺序

**动手练习：** 如果 A 释放的是整个根而非自己的栈，指出 B 最早在哪一步会失败。B 恢复时陷阱或最后引用数不为零，优先查资源生命周期，而不是打印字串。

```bash
make -C source BUILD=../build/ch08 qemu 2>&1 | tee evidence/ch08/serial.log
```

预期看到如下输出。看到最后一行后按 **Ctrl+A**、**X** 退出。

```text
[thread] shared address space ready; refs=2
A1
B2
[thread] exit A status=0x00 refs=1
B3
[thread] exit B status=0x00 refs=0
[thread] shared address space reclaimed
```

两个终端分别运行 `make -C source BUILD=../build/ch08 qemu-gdb` 和 `gdb-multiarch -q build/ch08/kernel.elf`。在 GDB 中录制两次主动让出和最后一次释放：

```gdb
set logging file evidence/ch08/gdb-threads.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
p shared_space.refs
hbreak *vm_space_destroy
continue
p shared_space.refs
p/x $satp
detach
set logging enabled off
quit
```

| 检查项           | 通过标准                                                                                  | 优先排查                                           |
| ---------------- | ----------------------------------------------------------------------------------------- | -------------------------------------------------- |
| 共享页表、独立栈 | 两次 `yield` 的 `satp` 相同，SP 分别是 `0x20002ff0` 和 `0x20006ff0`，引用数都为 2 | 是否给两个线程传入了同一个地址空间，栈基址是否不同 |
| A 退出后 B 继续  | A 退出时输出 `refs=1`，随后 B 输出 `B3`                                               | A 退出是否只撤销自身的栈，计数是否只减一次         |
| 最后释放         | GDB 进入 `vm_space_destroy` 时引用数为零，`satp` 已切回内核根表                       | `space_put` 的释放条件、切根和撤销映射顺序       |

脱离 GDB 后，等待串口显示回收结果，再退出 QEMU。

本章示例在 QEMU 10.2.1 上实测通过。两个线程让出时 `satp` 相同而用户 SP 不同。A 退出时引用数为 1，B 随后写出 `B3`；最后进入 `vm_space_destroy` 时引用数为 0，`satp` 已与两个线程让出时的值不同。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch09"></a>

## 第 9 章　抢占调度、三核启动与 SMP 基础设施

> **动手入口：** [本章源码](learn/09-preemption/) · [手动验收](#verify-ch09) · 自动验收 `python3 scripts/learn.py verify 09`。先想一想：多任务一定需要多核吗？

第八章的线程要主动调用 `yield` 才会换人。本章用时钟中断让两个用户线程即使一直轮询也能交替执行。同时让 QEMU 的三个 hart 都进入 S 态，各自使用启动栈并完成上线登记。用户调度仍由 hart 0 独占，hart 1 和 hart 2 完成初始化后等待。这样可以分别验证抢占和多 hart 启动，第 10 章再引入共享资源的并行访问。

### 9.1　确定启动约定

```bash
mkdir -p evidence/ch09
```

| 对象     | hart 0                                     | hart 1、2                                      |
| -------- | ------------------------------------------ | ---------------------------------------------- |
| 复位入口 | 设置独立启动栈，清零全局 BSS               | 设置各自的启动栈                               |
| S 态入口 | `s_main`，初始化全局内核和页表           | `smp_secondary`，等候页表发布                |
| 上线之后 | 等待全部 hart 就绪，运行用户线程和时钟调度 | 切入内核页表，安装本 hart 的陷阱入口，然后等待 |

### 9.2　为三个 hart 建立独立启动栈

在 `source/linker.ld` 中用下面的段替换旧的 `.stack`。保留紧随其后的、按页对齐的 `__kernel_end`，物理页分配器会据此避开全部启动栈。

```ld
    .stack ALIGN(16) (NOLOAD) : {
        __boot_stack_base = .;
        . += 3 * 4096;
        __stack_top = .;
    } :data
```

替换 `source/boot/entry.S`：

```asm
    .equ HART_LIMIT, 3
    .equ STACK_SHIFT, 12

    .section .text.boot, "ax", @progbits
    .balign 4
    .globl _start
    .type _start, @function
_start:
    csrci   mstatus, 8
    csrw    mie, zero
    lla     t0, m_park
    csrw    mtvec, t0

    csrr    a0, mhartid
    li      t0, HART_LIMIT
    bgeu    a0, t0, m_park

    lla     sp, __boot_stack_base
    addi    t0, a0, 1
    slli    t0, t0, STACK_SHIFT
    add     sp, sp, t0

    bnez    a0, .Lstart_m
    lla     t0, __bss_start
    lla     t1, __bss_end

.Lclear_bss:
    bgeu    t0, t1, .Lstart_m
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lclear_bss

.Lstart_m:
    tail    m_start
    .size _start, . - _start

    .balign 4
    .type m_park, @function
m_park:
    wfi
    j       m_park
    .size m_park, . - m_park

    .section .data.boot, "aw", @progbits
    .balign 4
    .globl boot_ready
boot_ready:
    .word   0
```

各 hart 的栈顶是 `__boot_stack_base + (hartid + 1) × 4096`。把发布标记 `boot_ready` 放在 ELF 的可装载数据段里，QEMU 复位前就已将其装载为零。这样从 hart 可以等待这个标记，而 hart 0 此时仍在清零 BSS。

在 `source/boot/mstart.S` 中，将最后从 `lla t0, s_main` 到 `mret` 的片段替换为：

```asm
    beqz    a0, .Lprimary
    lla     t0, smp_secondary
    j       .Lenter_s
.Lprimary:
    lla     t0, s_main
.Lenter_s:
    csrw    mepc, t0
    mret
```

所有 hart 都执行已有的 PMP、委托和 Sstc 设置。入口代码把 `mhartid` 放在 `a0`，`m_start` 保留这个参数，因此从 hart 的 C 入口能取得自己的编号。QEMU 在 `virt` 上通过 `-smp` 指定虚拟 CPU 数量。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html)

### 9.3　发布内核页表并确认上线

**新增 `source/kernel/smp.h`**

```c
#ifndef CORTEX_KERNEL_SMP_H
#define CORTEX_KERNEL_SMP_H

void smp_start(void);
_Noreturn void smp_secondary(unsigned long hart);

#endif
```

**新增 `source/kernel/smp.c`**

```c
#include "smp.h"
#include "panic.h"
#include "trap.h"
#include "../drivers/uart.h"

enum { HART_LIMIT = 3 };

_Static_assert(CORTEX_BOOT_HARTS >= 1 && CORTEX_BOOT_HARTS <= HART_LIMIT,
               "chapter supports one to three harts");

extern unsigned int boot_ready;
static unsigned long boot_satp;
static unsigned int online[HART_LIMIT];

static unsigned long read_time(void)
{
    unsigned long now;
    __asm__ volatile ("rdtime %0" : "=r"(now));
    return now;
}

void smp_start(void)
{
    __asm__ volatile ("csrr %0, satp" : "=r"(boot_satp));
    KASSERT((boot_satp >> 60) == 8);
    __atomic_store_n(&online[0], 1, __ATOMIC_RELEASE);
    __atomic_store_n(&boot_ready, 1, __ATOMIC_RELEASE);

    unsigned long started = read_time();
    for (unsigned int hart = 0; hart < CORTEX_BOOT_HARTS; ++hart) {
        while (__atomic_load_n(&online[hart], __ATOMIC_ACQUIRE) == 0) {
            KASSERT(read_time() - started < 100000000ul);
        }
        uart_puts("[smp] hart ");
        uart_putc((char)('0' + hart));
        uart_puts(" online in S-mode\n");
    }
}

_Noreturn void smp_secondary(unsigned long hart)
{
    while (__atomic_load_n(&boot_ready, __ATOMIC_ACQUIRE) == 0) {
    }

    KASSERT(hart > 0 && hart < HART_LIMIT);
    __asm__ volatile ("csrw satp, %0\n\tsfence.vma zero, zero"
                      :: "r"(boot_satp) : "memory");
    trap_init();
    __atomic_store_n(&online[hart], 1, __ATOMIC_RELEASE);

    for (;;) {
        __asm__ volatile ("wfi");
    }
}
```

主 hart 写好 `boot_satp` 后，以 release store 发布 `boot_ready`。从 hart 用 acquire load 看到发布后，才能使用页表。它写自己的 `satp`、刷新自己的地址转换并安装 `stvec`，最后发布上线状态。上线消息统一由 hart 0 输出，避免多个 hart 同时写串口。这里的原子标记负责一次性启动同步。

在 `source/kernel/main.c` 加入 `#include "smp.h"`，在最后的 `user_run();` **之前**调用 `smp_start();`，即先完成原有的 Sv39 验收，再发布内核页表。

在 `source/Makefile` 把 `CPUS ?= 1` 改为 `CPUS ?= 3`，给 `OBJECTS` 追加 `$(BUILD)/smp.o`，给 `main.o` 的依赖加上 `kernel/smp.h`，再加入：

```makefile
$(BUILD)/smp.o: kernel/smp.c kernel/smp.h kernel/panic.h kernel/trap.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_BOOT_HARTS=$(CPUS) -c $< -o $@
```

同一个 `CPUS` 既指定 QEMU 的 hart 数，也指定主 hart 要等待的上线数量。改变该参数时换一个 `BUILD` 目录，因为 Make 根据文件时间判断是否重编。

### 9.4　让时钟中断触发用户线程切换

在 `source/kernel/trap.h` 添加：

```c
void timer_user_start(void);
void timer_user_stop(void);
```

在 `source/kernel/user.h` 添加 `unsigned long user_preempt(struct trap_frame *frame, unsigned long pc);`。第八章的 `yield` 仍可用，下面让时钟中断复用同一个调度入口。

在 `source/kernel/trap.c` 的常量枚举添加 `PREEMPT_INTERVAL = 50000,`，紧接 `timer_deadline` 声明添加 `static int user_timer;`。在 `arm_timer` 中把设置比较值的赋值改成：

```c
    timer_deadline = now + (user_timer ? PREEMPT_INTERVAL : TIMER_INTERVAL);
```

在 `timer_demo_ticks` 后添加：

```c
void timer_user_start(void)
{
    __asm__ volatile ("csrci sstatus, 2" ::: "memory");
    user_timer = 1;
    arm_timer(read_time());
    __asm__ volatile ("csrs sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
}

void timer_user_stop(void)
{
    __asm__ volatile ("csrc sie, %0" :: "r"((unsigned long)SIE_STIE) : "memory");
    user_timer = 0;
}
```

在时钟中断分支中，紧接 `unsigned long now = read_time();` 插入下方代码，保留原来的三次启动节拍处理。周期约为 5 毫秒，用来演示调度。U 态执行时，可以接收已经单独使能的 S 态时钟中断，即使 S 态的全局中断使能位是关闭的。 [RISC-V S 态中断规范](https://docs.riscv.org/reference/isa/v20250508/priv/supervisor.html) · [RISC-V Sstc 规范](https://docs.riscv.org/reference/isa/v20250508/priv/sstc.html)

```c
        if (user_timer) {
            if (now >= timer_deadline) {
                arm_timer(now);

                if (frame->from_user != 0) {
                    unsigned long resume_pc = user_preempt(frame, pc);
                    __asm__ volatile ("csrw sepc, %0"
                                      :: "r"(resume_pc) : "memory");
                }
            }
            return;
        }
```

在 `source/kernel/user.c` 复用第八章的 `copy_frame` 和 `resume`。在 `resume` 和 `finish` 之间添加：

```c
unsigned long user_preempt(struct trap_frame *frame, unsigned long pc)
{
    copy_frame(&current->frame, frame);
    current->pc = pc;
    current->state = READY;
    return resume(frame, pick_next());
}
```

把 `ABI_SYS_YIELD` 分支中写入 `frame->a[0] = 0;` 之后的保存和切换代码替换为 `return user_preempt(frame, next_pc);`。在 `user_run` 调用 `user_enter` 前加入 `timer_user_start();`。在 `finish` 确认 `shared_space.refs == 0` 且根表已释放之后、打印回收消息以前加入 `timer_user_stop();`。

**两个返回地址的区别**。系统调用把 `ecall` 之后的地址交给调度器，定时器中断把原始 `sepc` 交给调度器。中断路径也保留原来的 `a0`。否则，时钟一到就可能跳过尚未执行的用户指令，或破坏用户程序正在使用的寄存器。

### 9.5　构造没有主动让出的用户程序

用下面的代码替换 `source/user/hello.S`。两个线程交替读写共享页上的阶段值。A 发布阶段 1 后要等 B 发布 2，B 发布 2 后又要等 A 发布 3。等待循环里没有 `ecall`，因此靠时钟抢占才能继续。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    addi    s0, a0, 'A'
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

    li      t1, 1
.Lb_wait_1:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_1
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 2
    sd      t0, 0(s2)

    li      t1, 3
.Lb_wait_3:
    ld      t0, 0(s2)
    bne     t0, t1, .Lb_wait_3
    li      s1, '2'
    jal     ra, .Lprint
    j       .Lsuccess

.Lthread_a:
    li      s1, '1'
    jal     ra, .Lprint
    li      t0, 1
    sd      t0, 0(s2)

    li      t1, 2
.La_wait_2:
    ld      t0, 0(s2)
    bne     t0, t1, .La_wait_2
    li      s1, '2'
    jal     ra, .Lprint
    li      t0, 3
    sd      t0, 0(s2)

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

.Lprint:
    mv      a0, s0
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    mv      a0, s1
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    li      a0, 10
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    ret
    .size _user_start, . - _user_start
```

这个共享阶段值由同一个 hart 上的两个用户线程交替访问。hart 1、2 没有运行该用户程序。

<a id="verify-ch09"></a>

### 9.6　验证三核上线和时钟抢占

**动手练习：** 用单 hart 作为对照，解释这为何能支持分时，却不能证明性能加速或跨 hart 用户调度。

分别运行三 hart 版和单 hart 对照版。看到地址空间回收消息后，按 **Ctrl+A**、**X** 退出对应的 QEMU，再运行下一条。

```bash
make -C source BUILD=../build/ch09 CPUS=3 qemu \
  2>&1 | tee evidence/ch09/serial-smp.log
make -C source BUILD=../build/ch09-single CPUS=1 qemu \
  2>&1 | tee evidence/ch09/serial-single.log
```

三 hart 版应显示 hart 0、1、2 上线。单 hart 版只显示 hart 0 上线。两种镜像都应按 `A1 → B1 → A2 → B2` 输出用户标记，随后两线程以 `0x00` 退出并释放共享地址空间。退出消息与最后一个用户标记的相对位置可能随时钟时序变化。

两个终端分别运行 `make -C source BUILD=../build/ch09 CPUS=3 qemu-gdb` 和 `gdb-multiarch -q build/ch09/kernel.elf`。在 GDB 输入：

```gdb
set logging file evidence/ch09/gdb-preempt.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
info threads
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
p/x ((struct trap_frame *)$a0)->user_sp
continue
p/x $scause
p/x $sepc
p/x $a1
p/x ((struct trap_frame *)$a0)->user_sp
detach
set logging enabled off
quit
```

| 检查项         | 通过标准                                                                                  | 优先排查                                                 |
| -------------- | ----------------------------------------------------------------------------------------- | -------------------------------------------------------- |
| 三个 hart 上线 | GDB 可枚举三个 CPU，串口显示三个 hart 均进入 S 态                                         | 启动栈布局、`mepc` 的入口选择、`boot_ready` 发布顺序 |
| 时钟驱动切换   | 两次停点的 `scause` 都为 `0x8000000000000005`，传入的 `a1` 分别与当次 `sepc` 相同 | `sie.STIE`、`stimecmp`、是否误把时钟的返回地址加了 4 |
| 用户上下文     | 两次停点的用户 SP 分别属于 A 与 B，串口有完整的四个标记                                   | 陷阱帧保存、`pick_next` 选择、暂停调试后是否继续运行   |
| 单 hart 对照   | 只有 hart 0 上线，用户线程仍可交替完成                                                    | `CPUS` 对应的独立构建目录与编译参数                    |

本章示例在 QEMU 10.2.1 上通过了三 hart 和单 hart 两次启动。三 hart 镜像的 GDB 会话枚举了 CPU 0、1、2，两次用户抢占都由 `scause=0x8000000000000005` 触发，交给调度器的恢复地址分别与当次 `sepc` 一致。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch10"></a>

## 第 10 章　原子操作、自旋锁、阻塞互斥与唤醒

> **动手入口：** [本章源码](learn/10-locks/) · [手动验收](#verify-ch10) · 自动验收 `python3 scripts/learn.py verify 10`。先想一想：自旋和阻塞都在等，谁能继续工作？

第九章启动了三个 hart，但只有 hart 0 在调度用户线程。本章先让三个 hart 并发更新两组内核计数器，再让 hart 0 上的两个用户线程争用同一把阻塞互斥锁。这样可以分别验证多核短临界区的自旋保护，以及等待较久时的线程阻塞和唤醒。

### 10.1　约定验收

```bash
mkdir -p evidence/ch10
```

| 实验     | 验证什么                                                                      |
| -------- | ----------------------------------------------------------------------------- |
| 原子加法 | 三个 hart 各加 2,000 次，最终总数为 6,000                                     |
| 自旋锁   | 三个 hart 保护同一个普通计数器，最终总数也为 6,000                            |
| 阻塞互斥 | A 持锁时 B 进入 `BLOCKED`。A 解锁后把锁交给 B，B 被调度回来后读取临界区数据 |

### 10.2　实现原子计数与自旋锁

**新增 `source/kernel/sync.h`**

```c
#ifndef CORTEX_KERNEL_SYNC_H
#define CORTEX_KERNEL_SYNC_H

void sync_hart_run(unsigned int hart, unsigned int participants);
void sync_verify(unsigned int participants);

#endif
```

**新增 `source/kernel/sync.c`**

```c
#include "sync.h"
#include "panic.h"
#include "../drivers/uart.h"

enum { HART_LIMIT = 3, ROUNDS = 2000 };

struct spinlock {
    unsigned int held;
};

static struct spinlock counter_lock;
static unsigned int atomic_counter;
static unsigned int protected_counter;
static unsigned int ready[HART_LIMIT];
static unsigned int done[HART_LIMIT];

static void spin_lock(struct spinlock *lock)
{
    while (__atomic_exchange_n(&lock->held, 1, __ATOMIC_ACQUIRE) != 0) {
        while (__atomic_load_n(&lock->held, __ATOMIC_RELAXED) != 0) {
        }
    }
}

static void spin_unlock(struct spinlock *lock)
{
    __atomic_store_n(&lock->held, 0, __ATOMIC_RELEASE);
}

void sync_hart_run(unsigned int hart, unsigned int participants)
{
    KASSERT(participants > 0 && participants <= HART_LIMIT);
    KASSERT(hart < participants);

    __atomic_store_n(&ready[hart], 1, __ATOMIC_RELEASE);
    for (unsigned int i = 0; i < participants; ++i) {
        while (__atomic_load_n(&ready[i], __ATOMIC_ACQUIRE) == 0) {
        }
    }

    for (unsigned int n = 0; n < ROUNDS; ++n) {
        __atomic_fetch_add(&atomic_counter, 1, __ATOMIC_RELAXED);

        spin_lock(&counter_lock);
        ++protected_counter;
        spin_unlock(&counter_lock);
    }
    __atomic_store_n(&done[hart], 1, __ATOMIC_RELEASE);
}

void sync_verify(unsigned int participants)
{
    for (unsigned int i = 0; i < participants; ++i) {
        while (__atomic_load_n(&done[i], __ATOMIC_ACQUIRE) == 0) {
        }
    }

    KASSERT(__atomic_load_n(&atomic_counter, __ATOMIC_RELAXED) ==
            participants * ROUNDS);
    KASSERT(protected_counter == participants * ROUNDS);
    uart_puts("[sync] atomic and spinlock counters match\n");
}
```

独立计数器只需要不可分割的加法，因此用 relaxed。自旋锁用 acquire 取得锁、release 归还锁，让下一个持锁者看见前一个持锁者修改的普通数据。内层先读锁状态，避免锁被占用时反复尝试原子交换。这里的临界区只有一次加法，持锁过程不会等待 I/O 或主动调度。 [GCC 原子操作内建函数](https://gcc.gnu.org/onlinedocs/gcc/_005f_005fatomic-Builtins.html) · [RISC-V 原子指令扩展](https://docs.riscv.org/reference/isa/unpriv/a-st-ext.html)

在 `source/kernel/smp.c` 加入 `#include "sync.h"`，在 `smp_start` 完成全部上线检查和打印之后加入：

```c
    sync_hart_run(0, CORTEX_BOOT_HARTS);
    sync_verify(CORTEX_BOOT_HARTS);
```

在 `smp_secondary` 发布 `online[hart]` 后、进入 `wfi` 循环前加入：

```c
    sync_hart_run((unsigned int)hart, CORTEX_BOOT_HARTS);
```

从 hart 完成计数后仍返回等待。用户线程和互斥锁状态继续由 hart 0 处理。构建时给 `source/Makefile` 的 `OBJECTS` 追加 `$(BUILD)/sync.o`，给 `smp.o` 的依赖列表加 `kernel/sync.h`，并加入以下规则：

```makefile
$(BUILD)/sync.o: kernel/sync.c kernel/sync.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

### 10.3　增加阻塞互斥调用和观察字段

在 `source/abi/syscall.h` 的守卫内加入：

```c
#define ABI_SYS_MUTEX_LOCK 4
#define ABI_SYS_MUTEX_UNLOCK 5
#define ABI_EPERM 1
#define ABI_EDEADLK 35
```

| 调用             | 结果                                                                                           |
| ---------------- | ---------------------------------------------------------------------------------------------- |
| `mutex_lock`   | 锁空闲时立即取得并返回 0。已有其他持有者时挂起，取得锁后返回 0。当前持有者重复加锁返回 `-35` |
| `mutex_unlock` | 当前持有者释放锁或把锁交给等待线程，返回 0。其他线程解锁返回 `-1`                            |

本章只有一把演示锁和两个线程，因此一个等待槽就足够。等待线程保持对地址空间的引用，只退出就绪集合。解锁依次转移所有权、清空等待槽、把等待者设回 `READY`。它实际何时运行由调度器决定。

在 `source/abi/user_layout.h` 的守卫内加入：

```c
#define USER_MUTEX_ARMED_OFFSET   0
#define USER_MUTEX_WAITING_OFFSET 8
#define USER_MUTEX_VALUE_OFFSET   16
```

三个字段都在第八章的共享数据页里。A 持锁后写第一个字段。第二个字段是演示专用的观察点，内核只在 B 真正进入 `BLOCKED` 后写入。最后一个字段存放受锁保护的数据。这样可以稳定复现阻塞，再由 A 解锁，避免测试依赖两个线程恰巧在某一条指令间被抢占。

### 10.4　在线程调度器中实现等待和交接

在 `source/kernel/user.c` 中把线程状态枚举改成 `{ READY, RUNNING, BLOCKED, EXITED }`。在 `current` 声明之后添加：

```c
static struct thread *mutex_owner;
static struct thread *mutex_waiter;
static volatile unsigned long *mutex_demo_waiting;
```

在 `space_init` 末尾，为演示字段保留物理页的恒等映射地址。内核通过它报告 B 已阻塞，用户线程通过原先的用户映射读取同一字段。

```c
    mutex_demo_waiting = (volatile unsigned long *)
                         ((unsigned char *)data + USER_MUTEX_WAITING_OFFSET);
```

在 `user_preempt` 和 `finish` 之间加入以下三个函数。它们在 hart 0 的系统调用处理路径执行，此时 S 态全局中断关闭。因此更新等待者、线程状态和返回值的过程可串行完成。

```c
static unsigned long mutex_lock(struct trap_frame *frame, unsigned long next_pc)
{
    if (mutex_owner == 0) {
        mutex_owner = current;
        frame->a[0] = 0;
        uart_puts("[mutex] acquired ");
        uart_putc((char)('A' + current->id));
        uart_puts("\n");
        return next_pc;
    }

    if (mutex_owner == current) {
        frame->a[0] = (unsigned long)-ABI_EDEADLK;
        return next_pc;
    }

    KASSERT(mutex_waiter == 0);
    frame->a[0] = 0;
    copy_frame(&current->frame, frame);
    current->pc = next_pc;
    current->state = BLOCKED;
    mutex_waiter = current;
    *mutex_demo_waiting = 1;

    uart_puts("[mutex] blocked ");
    uart_putc((char)('A' + current->id));
    uart_puts("\n");
    return resume(frame, pick_next());
}

static void mutex_release(void)
{
    struct thread *previous = mutex_owner;
    KASSERT(previous != 0);

    if (mutex_waiter == 0) {
        mutex_owner = 0;
        return;
    }

    struct thread *next = mutex_waiter;
    KASSERT(next->state == BLOCKED);
    mutex_owner = next;
    mutex_waiter = 0;
    next->state = READY;

    uart_puts("[mutex] handoff ");
    uart_putc((char)('A' + previous->id));
    uart_puts(" -> ");
    uart_putc((char)('A' + next->id));
    uart_puts("\n");
}

static unsigned long mutex_unlock(struct trap_frame *frame, unsigned long next_pc)
{
    if (mutex_owner != current) {
        frame->a[0] = (unsigned long)-ABI_EPERM;
        return next_pc;
    }

    mutex_release();
    frame->a[0] = 0;
    return next_pc;
}
```

在 `finish` 中，紧接 `KASSERT(space != 0);` 插入下面的清理。持锁者退出也会释放锁，本章没有对未完成的临界区数据做恢复。

```c
    KASSERT(mutex_waiter != current);
    if (mutex_owner == current) {
        mutex_release();
    }
```

在 `finish` 确认共享地址空间引用数为零的断言之后添加 `KASSERT(mutex_owner == 0 && mutex_waiter == 0);` 与 `mutex_demo_waiting = 0;`，随后沿用原有的定时器关闭与等待逻辑。

在 `user_syscall` 的 `switch` 中、`default` 之前加入：

```c
    case ABI_SYS_MUTEX_LOCK:
        return mutex_lock(frame, next_pc);

    case ABI_SYS_MUTEX_UNLOCK:
        return mutex_unlock(frame, next_pc);
```

被阻塞线程的保存现场已经把 `a0` 设为 0，返回 PC 指向 `ecall` 之后。它只有在锁转交给自己并再次被选中时，才会从那里继续。第八章的 `pick_next` 只选 `READY`，因此阻塞等待期间该线程不会继续执行。

### 10.5　构造持锁、阻塞和唤醒的用户程序

替换 `source/user/hello.S`。A 先持锁并验证重复加锁错误。B 先验证非持有者解锁错误，再真正请求锁。A 只在内核报告 B 已阻塞之后写数据并解锁。B 醒来后核对数据，并用一次成功解锁确认自己确实拿到了所有权。

```asm
#include "../abi/syscall.h"
#include "../abi/user_layout.h"

    .section .text.user, "ax", @progbits
    .globl _user_start
    .type _user_start, @function
_user_start:
    li      s2, USER_SHARED_VA
    beqz    a0, .Lthread_a

.Lwait_armed:
    ld      t0, USER_MUTEX_ARMED_OFFSET(s2)
    beqz    t0, .Lwait_armed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    li      t0, -ABI_EPERM
    bne     a0, t0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed
    ld      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      t1, 42
    bne     t0, t1, .Lfailed

    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed

    lla     s0, .Lobserved
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lsuccess
    li      a7, ABI_SYS_PUTCHAR
    ecall
    bnez    a0, .Lfailed
    addi    s0, s0, 1
    j       .Lprint

.Lthread_a:
    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    bnez    a0, .Lfailed

    li      a7, ABI_SYS_MUTEX_LOCK
    ecall
    li      t0, -ABI_EDEADLK
    bne     a0, t0, .Lfailed

    li      t0, 1
    sd      t0, USER_MUTEX_ARMED_OFFSET(s2)
.Lwait_blocked:
    ld      t0, USER_MUTEX_WAITING_OFFSET(s2)
    beqz    t0, .Lwait_blocked

    li      t0, 42
    sd      t0, USER_MUTEX_VALUE_OFFSET(s2)
    li      a7, ABI_SYS_MUTEX_UNLOCK
    ecall
    bnez    a0, .Lfailed

.Lsuccess:
    li      a0, 0
    j       .Lexit
.Lfailed:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang
    .size _user_start, . - _user_start

    .section .rodata.user, "a", @progbits
.Lobserved:
    .asciz  "[user] B woke with ownership and read 42\n"
```

这里 A 轮询的是**测试观察字段**，用于确保实验确实覆盖阻塞。真正争用互斥锁的 B 在系统调用中脱离运行队列，既没有在用户态轮询锁，也没有在内核中自旋等待锁。

<a id="verify-ch10"></a>

### 10.6　记录三核计数和阻塞现场

**动手练习：** 如果只唤醒 B、owner 却仍为空，lock 返回的契约还成立吗？B 没进展时查状态和保存的 PC；计数不一致时查原子更新、锁内存序和 done 汇合。

在项目根目录运行：

```bash
make -C source BUILD=../build/ch10 CPUS=3 qemu \
  2>&1 | tee evidence/ch10/serial.log
```

串口应依次出现以下关键消息。两条线程退出消息可能穿插其中，但退出状态都应为 `0x00`。看到地址空间回收后按 **Ctrl+A**、**X** 退出。

```text
[sync] atomic and spinlock counters match
[mutex] acquired A
[mutex] blocked B
[mutex] handoff A -> B
[user] B woke with ownership and read 42
```

两个终端分别运行 `make -C source BUILD=../build/ch10 CPUS=3 qemu-gdb` 和 `gdb-multiarch -q build/ch10/kernel.elf`。在 GDB 录制计数和两次有效解锁。条件断点跳过 B 在初始阶段故意发起的无权解锁。

```gdb
set logging file evidence/ch10/gdb-sync.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:1234
hbreak *user_run
continue
p atomic_counter
p protected_counter
disable 1
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 5 && mutex_owner == current
continue
p mutex_owner->id
p mutex_waiter->id
p mutex_waiter->state
continue
p mutex_owner->id
p mutex_waiter == 0
detach
set logging enabled off
quit
```

| 停点             | 预期结果                                           |
| ---------------- | -------------------------------------------------- |
| `user_run`     | 原子计数和自旋锁计数均为 6,000                     |
| A 第一次有效解锁 | 持有者为 0，等待者为 1，等待者的状态是 `BLOCKED` |
| B 随后的有效解锁 | 持有者为 1，等待槽为空，说明 B 已接手锁            |

脱离 GDB 后，等待 QEMU 的终端打印线程退出和回收结果，再退出 QEMU。

本章示例在 QEMU 10.2.1 上实测。GDB 两组计数均得到 6,000。A 解锁前观察到 B 为 `BLOCKED`，B 随后成为持有者且等待槽为空。串口确认 B 读取了 42，两线程均以 `0x00` 退出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

# 第四篇　磁盘文件、换页与权限

<a id="patch-labs"></a>

第 11–14 章的代码片段用于讲解寄存器、磁盘格式和控制流，需要整章代码时直接打开各章源码目录。顺做读者可[比较前后两章](#reference-patches)，验证通过后再应用到自己的仓库，不能用参考代码强制覆盖自定义实现。

<a id="lab-ch11"></a>

## 第 11 章　virtio-blk、磁盘镜像与交换区接口

> **动手入口：** [本章源码](learn/11-virtio/) · [手动验收](#verify-ch11) · 自动验收 `python3 scripts/learn.py verify 11`。先想一想：怎样证明字节到过磁盘，而不只在内存缓冲区里？

前十章的用户程序随内核一起装载，断电后也没有需要保留的运行数据。本章给 QEMU `virt` 接上一张 raw 镜像。内核在 S 态通过 virtio-mmio 向 `virtio-blk` 提交读写请求，再把连续八个扇区封装成一个 4 KiB 交换槽。我们先用一个测试扇区验证重启后还能读到写入的数据，不在本章格式化文件区，也不把任何用户页换出。

### 11.1　划分磁盘

```bash
mkdir -p evidence/ch11
```

顺做时按正文实现，需要补齐时可[对照第 11 章差异](#reference-patches)。跳章时直接用[本章源码](learn/11-virtio/)进入验收；下文源码链接指向当前章目录。

这里的扇区是 virtio-blk ABI 规定的 **512 字节**单位，不是宿主机文件系统的块大小。8 MiB 等于 16,384 个扇区。区间采用左闭右开，`end` 本身不属于该区间。传输与设备约定见 [OASIS Virtio 1.2](https://docs.oasis-open.org/virtio/virtio/v1.2/virtio-v1.2.html)。

| 用途     | 绝对扇区区间       | 内容                                                     |
| -------- | ------------------ | -------------------------------------------------------- |
| 测试扇区 | `[0, 1)`         | 写入测试图样，重启时直接读取                             |
| 文件区   | `[1, 12288)`     | 本章不读写；第 12 章的文件系统逻辑块 0 从绝对扇区 1 开始 |
| 交换区   | `[12288, 16384)` | 2 MiB，包含 512 个 4 KiB 槽                              |

把边界放进 [`source/abi/disk_layout.h`](learn/11-virtio/source/abi/disk_layout.h)，让文件区和交换区共享同一份布局约定，不在各模块里重复填写扇区数字。

```c
#define DISK_SCRATCH_SECTOR  0ul
#define DISK_FS_FIRST        1ul
#define DISK_FS_END          12288ul
#define DISK_SWAP_FIRST      DISK_FS_END
#define DISK_SWAP_END        16384ul
```

修改 [`source/Makefile`](learn/11-virtio/source/Makefile)，让默认 `all` 成为内核与镜像的构建入口，`qemu` 和 `qemu-gdb` 也依赖 `disk`。在 `.PHONY` 中加入 `disk`，镜像只在目标路径不存在时以独占创建模式 `xb` 建立：

```makefile
DISK ?= $(BUILD)/disk.img
QEMU_DISK = -global virtio-mmio.force-legacy=false \
    -drive if=none,id=cortex-disk,format=raw,cache=writethrough,file="$(DISK)" \
    -device virtio-blk-device,drive=cortex-disk

all: $(KERNEL) disk

disk: | $(BUILD)
	test -e "$(DISK)" || python3 -c 'import sys; open(sys.argv[1], "xb").truncate(8 * 1024 * 1024)' "$(DISK)"
```

在两个 QEMU 目标的命令中加入 `$(QEMU_DISK)`。`-drive if=none` 只创建后端，`-device virtio-blk-device` 才把它接到 virtio-mmio 总线上。`virtio-mmio.force-legacy=false` 显式使用现代传输；旧版 MMIO 和 PCI 设备都不是本章的目标。`cache=writethrough` 用于本章的重启实验；驱动未协商 `FLUSH`，实验也不模拟突然掉电或提供文件系统崩溃一致性保证。

请使用 `build/` 下的实验镜像，不要把 `DISK` 指向真实块设备、宿主机文件或其他系统的磁盘镜像。启动自测会写测试扇区和首尾交换槽。按本章命令运行时，默认镜像在 `build/ch11/disk.img`，`build/` 已被 Git 忽略。要重新做首启实验，换一个尚不存在的 `DISK` 路径，不要覆盖已写入的镜像。

### 11.2　在 Sv39 下发现并初始化设备

QEMU `virt` 在 `0x10001000` 到 `0x10008000` 布置八个 virtio-mmio 槽，每槽占一页。只把 UART 映射到页表还不够：开启 `satp` 后，读这些设备寄存器也需要映射。在 [`source/mm/vm.c`](learn/11-virtio/source/mm/vm.c) 的 `vm_init()` 中，紧接 UART 映射加入：

```c
for (unsigned int i = 0; i < VIRTIO_MMIO_SLOTS; ++i) {
    unsigned long pa = VIRTIO_MMIO_BASE + i * VIRTIO_MMIO_STRIDE;
    map_page(root, pa, pa, PTE_R | PTE_W);
}
```

这些常量定义在 [`source/drivers/virtio_blk.h`](learn/11-virtio/source/drivers/virtio_blk.h)，步长为 `0x1000`。PTE 不置 `U` 或 `X`：这是内核对设备寄存器的读写窗口，不能交给用户态，也不从这里取指。设备可能被接到任意空槽，不把某次实验的基址写死在驱动里。

在 [`source/drivers/virtio_blk.c`](learn/11-virtio/source/drivers/virtio_blk.c) 实现 `virtio_blk_init()`。寄存器按 32 位访问，状态位累加写回 `Status`，不要每一步把前面已置的位清掉。

| 顺序 | 操作                                                            | 检查                                                                                     |
| ---- | --------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| 1    | 扫描八个槽                                                      | `MagicValue == 0x74726976`，`DeviceID == 2`（块设备），`Version == 2`（现代 MMIO） |
| 2    | `Status = 0` 复位，再依次加上 `ACKNOWLEDGE`、`DRIVER`     | 等设备确认 `Status` 回到 0 才开始协商                                                  |
| 3    | 选择设备特性低、高两页；把支持的位写入对应驱动特性页            | 拒绝只读设备，只接受第 32 位 `VIRTIO_F_VERSION_1`，即高页的第 0 位                     |
| 4    | 加上 `FEATURES_OK`                                            | 读回确认设备没有清掉该位                                                                 |
| 5    | 选择队列 0，配置 8 项 split virtqueue，并填写三块队列的物理地址 | `QueueNumMax >= 8` 且队列未启用；最后置 `QueueReady`、`DRIVER_OK`                  |
| 6    | 读取设备配置中的 64 位 `capacity`                             | 先后读取两次 `ConfigGeneration`；只有代数一致时才采纳低、高两半拼成的容量              |

MMIO 寄存器用于通知设备，不搬运扇区内容。设备通过 DMA 访问内存中的 descriptor table、available ring 和 used ring。队列地址分别写到 `0x080`、`0x090`、`0x0a0` 开始的一对低、高地址寄存器。当前内核把 RAM 恒等映射，队列、请求头、状态字节和 bounce buffer 都是内核 RAM 中的静态对象，因此这些对象的内核地址就是设备要用的来宾物理地址。这个等式不适用于任意虚拟地址，更不适用于用户指针。

### 11.3　用三个描述符完成一次扇区请求

本章只让 hart 0 在启动期使用磁盘。同一时刻最多有一个在途请求，因此可以重复使用描述符 0、1、2；暂不实现队列锁、中断处理或阻塞式 I/O。descriptor table、available ring 和 used ring 分别至少按 16、2、4 字节对齐。

| 描述符 | 内容                                                         | 设备视角的访问方向                                                                                            |
| ------ | ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------- |
| 0      | 16 字节请求头：`type`、`reserved`、绝对扇区号 `sector` | 设备读；设置 `NEXT`                                                                                         |
| 1      | `count * 512` 字节数据                                     | `BLK_OUT` 写盘时设备读；`BLK_IN` 读盘时设备写，所以只在读盘请求上设置 `DESC_WRITE`；两者都设置 `NEXT` |
| 2      | 1 字节完成状态                                               | 设备写；设置 `DESC_WRITE`，不设 `NEXT`                                                                    |

`virtio_blk_read()` 和 `virtio_blk_write()` 返回 0 表示成功，返回 `-1` 表示参数越界或传输失败。一次请求限 1 到 8 个扇区。边界判断先排除 `sector >= capacity`，再比较 `count > capacity - sector`，避免用可能发生溢出的 `sector + count` 做判断。写盘先把调用者的数据复制到 bounce buffer，读盘只在设备成功完成后再把数据复制给调用者。

`transfer()` 填好三个描述符后，发布描述符链的首项 0。写入 available ring 的槽位，再更新 `avail.idx`，最后通知队列 0：

```c
uint16_t offered = avail.idx;
avail.ring[offered % QUEUE_SIZE] = 0;
io_fence();
avail.idx = (uint16_t)(offered + 1);
io_fence();
write_reg(MMIO_QUEUE_NOTIFY, 0);
```

`io_fence()` 执行 RISC-V `fence iorw, iorw`，同时用 `memory` clobber 约束编译器。第一个屏障保证设备看到新索引时描述符已发布，第二个保证通知不会先于索引对设备可见。索引按 16 位递增，访问队列数组时才对队列长度取模。

设备完成后推进 `used.idx`。驱动轮询这个 `volatile` 字段，观察到变化后先执行屏障，再读取完成项、状态和数据。因为只有一个在途请求，`used.idx` 应刚好前进一项，完成项的 `id` 必须是描述符链首项 0。状态字节为 0 才算成功；一次成功写盘的 `used.len` 是 1，一次成功读取 4 KiB 的 `used.len` 是 4,097。这些长度只计算**设备写回**的字节，不计请求头，也不计设备读走的写盘数据。

这里没有启用 PLIC 的设备中断。驱动在 available ring 设置抑制完成通知的标志（它是提示），如果 MMIO 中仍有完成通知，则在轮询收尾时确认清除。超时直接停在断言，而不是返回后复用队列：超时时设备可能仍持有这些 DMA 缓冲区，只有重置并确认设备不再访问后才能安全继续。

### 11.4　把一个交换槽映射到八个扇区

新增 [`source/mm/swap.h`](learn/11-virtio/source/mm/swap.h) 和 [`source/mm/swap.c`](learn/11-virtio/source/mm/swap.c)。`PAGE_SIZE / BLK_SECTOR_SIZE == 8`，槽数量由交换区长度除以每槽扇区数得出。`swap_read()` 和 `swap_write()` 总是传输整整一页，使用同一个绝对扇区换算：

```c
static uint64_t slot_sector(unsigned long slot)
{
    return DISK_SWAP_FIRST + slot * SWAP_SECTORS_PER_SLOT;
}

int swap_read(unsigned long slot, void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_read(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}

int swap_write(unsigned long slot, const void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_write(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}
```

槽 0 对应扇区 `[12288, 12296)`，槽 511 对应 `[16376, 16384)`。必须在换算前检查槽号，不能把这项检查交给块设备：即使镜像比 8 MiB 大，槽 512 也不属于交换区。槽号的分配、回收与页表更新留给第 13 章，`swap_write()` 不改变任何 PTE，调用者也必须自己保证缓冲区至少有一页。

<a id="verify-ch11"></a>

### 11.5　接入启动并验证镜像字节

**动手练习：** 计算第 511 槽的首末扇区，解释即使硬盘容量还有余量，为什么也拒绝第 512 槽。找不到合适设备时查 `virtio-mmio.force-legacy=false`；队列卡住时查描述符方向、地址单位、发布与通知顺序。绝不指向真实磁盘。验证器使用自己临时镜像，不接触 Make 自动创建的那张盘。

在 [`source/kernel/main.c`](learn/11-virtio/source/kernel/main.c) 的 `s_main()` 中，保留原来的 Sv39 缺页故障开关；在它之后、`smp_start()` 之前加入：

```c
virtio_blk_init();
disk_self_test();
smp_start();
user_run();
```

把 `virtio_blk.o`、`swap.o`、`disk_test.o` 加入 Makefile 的 `OBJECTS`，并为各自的源文件和头文件添加依赖。构建方式仍与第 10 章相同。

[`source/kernel/disk_test.c`](learn/11-virtio/source/kernel/disk_test.c) 先检查设备容量覆盖整个布局，然后分配一页临时内存，避免把 4 KiB 数组压进只有 4 KiB 的启动栈。测试扇区为空时，写入确定的图样再读回；如果已经是该图样，则对该扇区只读不写，确认不是靠启动时重写才得到正确数据。遇到其他内容就停在断言，不覆盖未知扇区。首尾两个交换槽先写入不同的整页图样，再分别读回，避免单个槽立即写后读掩盖两个槽实际指向同一个扇区的问题。最后验证越界请求返回 `-1` 并归还临时页。

```bash
make -C source BUILD=../build/ch11 CPUS=3 all
make -C source BUILD=../build/ch11 CPUS=3 qemu
```

用新镜像启动时，串口应依次出现：

```text
[disk] modern virtio-blk ready; image has at least 8 MiB
[disk] scratch sector written and read back
[swap] first and last slots passed 4 KiB read/write
[disk] out-of-range sectors and swap slots rejected
```

等到第 10 章的 `[thread] shared address space reclaimed` 出现后，按 **Ctrl+A**、**X** 退出 QEMU。用相同命令再次启动，第二行应换成 `[disk] scratch sector retained from a previous boot`。

也可以从项目根目录运行 [`tests/ch11_disk.py`](learn/11-virtio/tests/ch11_disk.py) 捕获完整证据。脚本启动实际的 QEMU 内核，但全程使用自己的临时镜像，不接触手工实验的 `build/ch11/disk.img`。它逐字节比较 raw 文件，检查文件区两端的哨兵以及未写入的扇区，不只检查串口是否打印成功。

```bash
set -o pipefail
python3 -I tests/ch11_disk.py build/ch11/kernel.elf \
  | tee evidence/ch11/disk-regression.log
```

| 情况               | 验收结果                                               |
| ------------------ | ------------------------------------------------------ |
| 8 MiB 镜像首次启动 | 测试扇区、首尾交换槽内容符合预期；其余扇区逐字节不变   |
| 同一镜像重启       | 读取上次写入的测试扇区；三核同步和用户线程回收仍通过   |
| 镜像尾部多出 4 KiB | 槽 512 仍然被拒绝，镜像尾部哨兵不变                    |
| 1 MiB 镜像         | `disk image too small`，镜像字节不变                 |
| 不挂载镜像         | `virtio-blk device not found`，而不是挂在 I/O 等待中 |

### 11.6　用 GDB 检查一次写页和一次读页

用手工实验的 8 MiB 镜像启动，两个终端分别运行：

```bash
make -C source BUILD=../build/ch11 CPUS=3 GDB_PORT=12311 qemu-gdb
gdb-multiarch -q build/ch11/kernel.elf
```

在 GDB 中，用 `$a1 == 8` 跳过单扇区测试，停在第一个整页写入和第一个整页读取上。`finish` 等待当前请求完成，返回后再检查描述符和 used ring。

```gdb
set logging file evidence/ch11/gdb-virtio.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12311
hbreak *disk_self_test
continue
p/x mmio_base
p capacity
p avail.idx
p used.idx
disable 1
hbreak *virtio_blk_write if $a1 == 8
continue
finish
p header
p desc[1].flags
p avail.idx
p used.idx
p used.ring[(used.idx - 1) % 8].len
p status_byte
disable 2
hbreak *virtio_blk_read if $a1 == 8
continue
finish
p header
p desc[1].flags
p avail.idx
p used.idx
p used.ring[(used.idx - 1) % 8].len
p status_byte
detach
set logging enabled off
quit
```

本章在 QEMU 10.2.1 上实测。设备出现在 `0x10008000`，容量为 16,384 个扇区，初始化后两个队列索引均为 0。观察到的两次请求都访问槽 0，且状态均为 0：

| 请求       | `header.type` | `header.sector` | 数据描述符 `flags`      | `used.len` |
| ---------- | --------------- | ----------------- | ------------------------- | ------------ |
| 4 KiB 写盘 | 1               | 12288             | 1（`NEXT`）             | 1            |
| 4 KiB 读盘 | 0               | 12288             | 3（`NEXT` + `WRITE`） | 4097         |

使用已经写过测试扇区的镜像时，两次完成的 `avail.idx` 与 `used.idx` 分别同为 2 和 4。新镜像会额外写入并读回测试扇区，绝对索引会不同；要核对的是每次请求返回时两者一致。脱离 GDB 后等线程回收，再从 QEMU 退出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch12"></a>

## 第 12 章　文件系统、inode 权限字段与重启持久化

> **动手入口：** [本章源码](learn/12-filesystem/) · [手动验收](#verify-ch12) · 自动验收 `python3 scripts/learn.py verify 12`。先想一想：文件名可用之前，磁盘需要先有什么？

第 11 章能读写扇区，但扇区不认识文件名。本章在已经划出的文件区里实现 **CortexFS v1**：用根目录把文件名映射到 inode，用 inode 记录文件的长度、位置、所有者和权限。第一次启动创建两个文件，第二次启动只挂载和读取，再比较两次运行留下的镜像字节。

这是一种教学用磁盘格式，不兼容 FAT 或 ext4。它只有一个根目录，最多 16 个普通文件，每个文件最多 32 KiB；暂不支持子目录、删除、链接和日志。不增加用户态系统调用：这一章在内核中传入两个固定的 UID，第 14 章再接上实际任务身份和用户内存检查。

### 12.1　约定文件区布局

```bash
mkdir -p evidence/ch12
```

顺做时按正文实现，需要补齐时可[对照第 12 章差异](#reference-patches)。跳章时直接用[本章源码](learn/12-filesystem/)进入验收；下文源码链接指向当前章目录。

每个文件系统逻辑块就是一个 512 字节扇区。在 `source/abi/disk_layout.h` 中，文件区为绝对扇区 `[1, 12288)`，所以逻辑块号加 `DISK_FS_FIRST` 才是提交给 virtio-blk 的扇区号。不要在 inode 中混用这两种编号。

| 文件系统逻辑块    | 绝对扇区          | 内容                                    |
| ----------------- | ----------------- | --------------------------------------- |
| 0                 | 1                 | 超级块：签名、版本、块大小与各区的位置  |
| 1                 | 2                 | inode 表：16 个 32 字节记录             |
| 2                 | 3                 | 根目录：16 个 32 字节条目               |
| `[3, 1027)`     | `[4, 1028)`     | 文件数据，每个 inode 固定配 64 个逻辑块 |
| `[1027, 12287)` | `[1028, 12288)` | 文件区剩余空间，v1 不使用               |

扇区 0 仍是上一章的测试扇区。交换区仍从绝对扇区 12288 开始，毋须移动，也不参与本章的挂载。文件系统自己的 `read_blocks()` 和 `write_blocks()` 在换算扇区号前先检查完整的逻辑块区间，不能只依赖块设备的整盘容量检查。

### 12.2　建立超级块、目录项和 inode

在 [`source/fs/fs.c`](learn/12-filesystem/source/fs/fs.c) 中定义磁盘记录。超级块以八字节的 `CORTEXFS` 为签名（没有字符串结束符），后面是八个 32 位整数：版本 `1`、块大小 `512`、文件区块数 `12287`、inode 表块号 `1`、根目录块号 `2`、数据起始块号 `3`、inode 数 `16`、每文件块数 `64`。余下字节保留为 0。

```c
struct fs_inode {
    uint32_t size;
    uint32_t owner;
    uint32_t first_block;
    uint16_t mode;
    uint8_t reserved[18];
};

struct fs_dirent {
    uint32_t inode_no; /* 0 means empty; otherwise the inode table index + 1. */
    char name[FS_NAME_MAX + 1];
};
```

在当前的小端 RV64 目标上，这些定宽整数直接按小端存入镜像。用 `_Static_assert` 检查三种元数据的实际大小都恰好占一块（inode、目录项各按整张表计算），并确认所有数据区间都落在文件区内。宿主机测试用 Python `struct` 的 `<` 显式指定小端，独立核对布局。

目录项记录的是名字和 inode 号；大小、所有者、权限和数据块位置在 inode 中。inode 号从 1 起算，0 表示目录槽为空。根目录只有一张表，本身不占文件 inode。v1 不做动态块分配：第 `i` 个槽（从 0 起算）的固定区间起于 `3 + i * 64`。这样可以直接算出文件的第一个逻辑块，不需要位图；代价是短文件也会占用一个编号和整个预留区间。

`fs_mount()` 依次读入三个元数据块，再决定是否允许写盘：

1. **三个块全零**：写入 v1 超级块，原先全零的 inode 表和目录已经是空表，返回 `FS_FORMATTED`。这里判定的是三个元数据块全零，不是扫描整盘；只给 Cortex-Σ 的实验镜像使用。
2. **超级块与 v1 格式吻合**：检查每个已发布的目录项。inode 号要与槽一致，名字必须在 28 字节字段内结束，同一根目录不能重名。对应 inode 的起始逻辑块必须等于该槽的固定起点，大小不得超过 32 KiB，权限和保留字段也必须合法。全部通过才挂载。
3. **其他情况**：返回 `FS_ERR_CORRUPT`，不把未知格式或损坏元数据当作空盘。尤其不能因为超级块是零，就忽略非空的 inode 表或根目录表。

挂载并不检查文件数据的内容，也不是修复工具。本章把已挂载的目录和 inode 表保留在内核内存；新的 QEMU 进程必须从镜像重新读入，不能沿用前一次启动的内存副本。

### 12.3　按名字创建、读取和替换文件

在 [`source/fs/fs.h`](learn/12-filesystem/source/fs/fs.h) 中声明以下内核接口。这里的 `name` 是根目录下的单个分量，例如 `notes.bin`，不含 `/`；最长 27 字节，不接受 `.`、`..` 等特殊名字。

| 接口                                      | 职责                                                         |
| ----------------------------------------- | ------------------------------------------------------------ |
| `fs_create(name, owner, mode)`          | 找一个空槽，创建空 inode，再把名字写入根目录；不覆盖已有文件 |
| `fs_stat(name, &info)`                  | 返回 inode 号、长度、所有者和模式，不读文件数据              |
| `fs_read(name, uid, offset, dest, len)` | 先检查读权限，再从偏移处读至多 `len` 字节；到 EOF 返回 0   |
| `fs_write(name, uid, src, len)`         | 先检查写权限，再用所给字节替换整个文件；不是追加或按偏移写入 |

创建文件时先写 inode 表，再写根目录块。名字是发布点：如果还没写目录项，查找不会命中这个 inode。有效文件的定位公式如下，其中 `offset` 是文件内部的字节偏移：

```c
uint32_t block = inode->first_block + offset / FS_BLOCK_SIZE;
unsigned int skip = offset % FS_BLOCK_SIZE;
```

`fs_read()` 先排除 `offset >= size`，再把长度截到 `size - offset`。对齐的完整块可以批量读入调用者缓冲区，每批最多八个扇区；不对齐的部分先把单块读进 512 字节临时缓冲区，再拷贝所需字节。以偏移 509 读取 11 字节时，前 3 字节来自一块末尾，后 8 字节来自下一块。

替换文件时先写数据，最后写回 inode 的新长度。不满一块的尾部补零再写盘，读者只会读到 inode 记录的长度。若设备报告写失败，清除内存中的挂载状态，避免继续用可能已和磁盘不同步的表。这一写入顺序不构成事务：数据是原地覆盖的，没有日志或双写，也不保证意外掉电后能恢复。我们验证的是沿用第 11 章 `cache=writethrough` 配置下的**正常退出与重新启动**。

### 12.4　把读写权限放在数据 I/O 之前

CortexFS 的 `mode` 保存常见的三个八进制权限位组，`r` 为 4、`w` 为 2、`x` 为 1。本章只选择所有者位组或其他人位组，不查组，也不使用执行位；UID 0 没有特殊绕过权。匹配所有者就只看所有者位，不因为缺了某个位再退回其他人位。

```c
static int can_access(const struct fs_inode *inode, uint32_t uid, unsigned int access)
{
    /* Owner and other classes only; group bits are stored but not consulted. */
    unsigned int bits = uid == inode->owner ? inode->mode >> 6 : inode->mode;
    return (bits & access) == access;
}
```

`fs_read()` 用 `ACCESS_READ = 4`，`fs_write()` 用 `ACCESS_WRITE = 2`。两者都先查到 inode 并完成授权，再进入读写数据块的循环。拒绝时返回 `FS_ERR_DENIED`（`-5`），不提交数据 I/O，也不修改调用者的读缓冲区。`fs_stat()` 此时不隐藏根目录名字与元数据。

| 文件           | 所有者和模式        | UID 1000 | UID 1001         |
| -------------- | ------------------- | -------- | ---------------- |
| `notes.bin`  | `1000` / `0600` | 可以读写 | 读写均拒绝       |
| `public.txt` | `1000` / `0644` | 可以读写 | 可以读，写入拒绝 |

这些接口接收的是内核信任的 UID 和缓冲区。不能把同一个签名直接暴露为可由用户填写 UID 的系统调用；第 14 章应从当前任务取得身份，并验证或拷贝用户虚拟地址，再调用文件系统。

<a id="verify-ch12"></a>

### 12.5　接入启动并验证两次运行

**动手练习：** 跟踪测试镜像里的一个目录项和 inode，找到它的数据区；解释为什么 `lookup` 成功不代表有读权限。若第二轮仍格式化，先查镜像是否被重置或落盘元数据不被接受。本课验证正常持久化和拒绝路径，不保证任意断电的崩溃一致性。

在 [`source/Makefile`](learn/12-filesystem/source/Makefile) 中编译并链接 `fs.o` 和 `fs_test.o`，把 `FS_DEMO`（默认 `1`）传给 `main.c`。在 `virtio_blk_init()` 之后、`smp_start()` 之前，选择要运行的演示：

```c
#if CORTEX_FS_DEMO
    fs_self_test();
#else
    disk_self_test();
#endif
```

这两个演示互斥。文件系统演示不重写第 11 章的测试扇区或首尾交换槽。它只在文件名不存在时创建文件：`notes.bin` 的 1,317 字节图样跨三个块，`public.txt` 是 25 字节文本，包含换行，不包含 C 字符串的结束符。每次启动都检查 inode 的 UID、模式和长度、访客的访问结果、文件内容、跨块读取和 EOF。演示不会重写同名现有文件来掩盖数据错误。

使用本章独立的 `build/ch12/disk.img`，不要挂载有其他内容的镜像或宿主机块设备：

```bash
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 all
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 qemu
```

首次启动空白镜像时，串口应出现：

```text
[fs] formatted blank CortexFS v1
[fs] created notes.bin (uid=1000 mode=0600)
[fs] created public.txt (uid=1000 mode=0644)
[fs] both inode owners, modes and sizes verified
[fs] visitor denied private read and both writes
[fs] owner read private payload; visitor read public text
[fs] EOF, cross-block read and invalid requests passed
```

看到 `[thread] shared address space reclaimed` 后，按 **Ctrl+A**、**X** 退出，再运行同一个 `qemu` 命令。第二次应出现 `[fs] mounted existing CortexFS v1`，没有格式化或创建消息；权限和内容校验仍要通过。若要重做首次启动，改用一个新的 `DISK` 路径，不覆盖已经验收的镜像。

### 12.6　用宿主机与 GDB 交叉取证

从根目录运行下面的宿主机回归。脚本使用临时镜像，不接触手工运行的 `build/ch12/disk.img`。

```bash
set -o pipefail
python3 -B tests/ch12_fs.py build/ch12/kernel.elf \
  | tee evidence/ch12/fs-regression.log
```

| 实验                                              | 核对结果                                                                       |
| ------------------------------------------------- | ------------------------------------------------------------------------------ |
| 空白元数据首次启动                                | 逐字节比对超级块、根目录、inode 及两份文件；测试扇区、交换区和其余扇区保持原值 |
| 同一张镜像重启                                    | UID、模式、长度和内容仍正确；整个 raw 文件与首次退出后完全一致                 |
| 外来超级块或超级块全零但目录和 inode 非空         | 拒绝挂载；不自动格式化或改写镜像                                               |
| 把 inode 的首块指向交换区，或把两个目录项改成同名 | 拒绝挂载；镜像保持不变                                                         |

在 QEMU 10.2.1 上以上用例均通过。要复跑第 11 章的回归，使用不同的构建目录，避免复用以另一组编译参数生成的 `main.o`：

```bash
make -C source BUILD=../build/ch12-disk-only CPUS=3 FS_DEMO=0 all
python3 -I tests/ch11_disk.py build/ch12-disk-only/kernel.elf
```

为了在 GDB 中看到授权前后的返回值，使用已经写过两个文件的镜像。两个终端分别运行：

```bash
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 GDB_PORT=12312 qemu-gdb
gdb-multiarch -q build/ch12/kernel.elf
```

在 `fs_read` 入口用 `$a1 == 1001` 只观察访客。`a0` 是文件名地址，`a3` 是目标缓冲区地址，`finish` 显示本次读的返回值：

```gdb
set logging file evidence/ch12/gdb-permissions.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12312
hbreak *fs_read if $a1 == 1001
continue
x/s $a0
p (unsigned int)$a1
p 'fs.c'::root[0]
p 'fs.c'::inodes[0].owner
p/o 'fs.c'::inodes[0].mode
set $dest = $a3
finish
x/1bx $dest
continue
x/s $a0
p (unsigned int)$a1
p 'fs.c'::root[1]
p 'fs.c'::inodes[1].owner
p/o 'fs.c'::inodes[1].mode
finish
detach
set logging enabled off
quit
```

实测第一站是 `notes.bin`，inode 1，所有者 1000、模式 `0600`，返回 `-5`，读缓冲区首字节仍为 `0xee`。第二站是 `public.txt`，inode 2，所有者同为 1000、模式 `0644`，同一个访客读到了 25 字节。脱离 GDB 后，等串口确认线程回收，再退出 QEMU。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch13"></a>

## 第 13 章　缺页、交换槽与真实页面置换

> **动手入口：** [本章源码](learn/13-swap/) · [手动验收](#verify-ch13) · 自动验收 `python3 scripts/learn.py verify 13`。先想一想：另三页到哪里去了？

第 11 章的 `swap_read()` 和 `swap_write()` 能搬运一整页，但当时只是用内核测试缓冲区验证磁盘。现在让 **U 态访存指令**触发缺页：用户程序写满 6 个匿名页，内核只允许其中 3 页同时驻留。超过配额时，Clock 选出牺牲页，把它写入交换区，再交还页框。用户再次读取该页时，内核从磁盘恢复内容并重试原指令。

### 13.1　限定换页范围

```bash
mkdir -p evidence/ch13
```

顺做时按正文实现，需要补齐时可[对照第 13 章差异](#reference-patches)。跳章时直接用[本章源码](learn/13-swap/)进入验收；下文源码链接指向当前章目录。

在 [`source/abi/user_layout.h`](learn/13-swap/source/abi/user_layout.h) 中加入匿名窗口的地址、页长和页数。页从 0 编号：第 0 页起于 `0x20010000`，第 5 页起于 `0x20015000`，`0x20016000` 已在窗口之外。

```c
#define USER_PAGE_BYTES  4096
#define USER_ANON_VA     0x20010000
#define USER_ANON_PAGES  6
#define USER_ANON_END    (USER_ANON_VA + USER_ANON_PAGES * USER_PAGE_BYTES)
```

用户代码、共享互斥演示页、两条用户栈以及页表均固定驻留，不计入匿名页配额。匿名窗口与这些固定用户映射使用同一张 Sv39 叶页表，因此启动时只需要留出六个空 PTE，不分配六个页框。这里的压力来自**每地址空间 3 页的匿名驻留配额**，不是让整机耗尽物理内存。

仍只有 hart 0 调度用户线程。换页在 S 态异常处理期间同步轮询磁盘；此时本 hart 不切换用户线程，其他 hart 也不运行同一地址空间。因此本章只做本地 TLB 刷新，不引入跨 hart 的页表锁或 TLB shootdown。

### 13.2　给每个匿名页记录一种状态

在 [`source/mm/vm.h`](learn/13-swap/source/mm/vm.h) 中定义 `struct vm_pager`，由 `struct address_space` 持有。两条线程共享地址空间，也就共享驻留配额、Clock 指针和交换槽记录。`backing[i]` 为 0 表示没有交换副本，为 `slot + 1` 表示拥有编号为 `slot` 的槽。这样真实的槽 0 不会与“没有槽”混淆。

| 匿名页状态 | 叶 PTE                    | `backing[i]` | 下一次读写                                   |
| ---------- | ------------------------- | -------------- | -------------------------------------------- |
| 尚未触碰   | 无效                      | 0              | 分配一个清零页框                             |
| 驻留       | 有效，`U/R/W`，无 `X` | 0              | 由硬件访问；`A=0` 时由硬件或内核记录新访问 |
| 已换出     | 无效                      | `slot + 1`   | 从对应交换槽读取一整页                       |

不要从 `V=0` 推断应当返回零页：**未访问过**和**数据已在磁盘上**在硬件看来都缺页，但软件必须区别处理。槽号存进内核侧表，不编码到 PTE。分配物理页仍用第 5 章的 `page_alloc()`，它会清零页框，即使取到的是刚被换出的旧页框。

在 [`source/mm/swap.c`](learn/13-swap/source/mm/swap.c) 中添加 `swap_slot_alloc()`、`swap_slot_free()` 和 `swap_slots_used()`。共有 512 个槽，位图中一位表示一个槽是否被占用。分配时从低编号起找空位；释放时检查编号在界内、确实被占用，再清掉该位。整页 I/O 仍调用上一章的接口：

```text
绝对扇区号 = DISK_SWAP_FIRST + slot * SWAP_SECTORS_PER_SLOT
每次传输   = 8 扇区 = 4 KiB
```

位图只存在于本次启动的内核内存里。释放槽不等于擦除磁盘上的旧字节；槽未被重新分配前，任何匿名页都不再引用它。换页数据不是重启后可以恢复的文件。不改变文件区 `[1, 12288)` 或交换区 `[12288, 16384)` 的边界。

### 13.3　从 U 态缺页回到同一条指令

在 [`source/kernel/trap.c`](learn/13-swap/source/kernel/trap.c) 中，只把 `from_user != 0` 的 **load page fault（13）**和 **store/AMO page fault（15）**交给 `user_page_fault(stval)`，再由它定位当前线程的共享地址空间。`vm_pager_fault()` 检查 `stval` 落在匿名窗口内，向下对齐到目标页。窗口外的缺页、取指缺页和 S 态缺页仍进入原有的 CSR 打印与 panic 路径。

```c
if (frame->from_user != 0 &&
    (cause == CAUSE_LOAD_PAGE_FAULT || cause == CAUSE_STORE_PAGE_FAULT)) {
    __asm__ volatile ("csrr %0, stval" : "=r"(value));
    if (user_page_fault(value)) {
        return; /* Retry the original instruction at sepc. */
    }
}
```

这里不要像 `ecall` 一样给 `sepc` 加 4。访存指令还没有完成；trap 入口保留了它的寄存器上下文，`sret` 之后应该重试该指令，而不是跳过它。对于缺少有效 PTE 的请求，分配页框前先检查匿名驻留配额：已经有 3 页驻留就必须先换出一页。

### 13.4　用 Clock 清访问位、写盘并回收页框

[`source/mm/vm.c`](learn/13-swap/source/mm/vm.c) 的 `evict_anon()` 从 `hand` 开始绕六个匿名页扫描，检查后指针前进一格，跳过无效 PTE。遇到仍有 `A=1` 的驻留页，清掉 `A` 并执行针对该 VA 的 `sfence.vma`，给它一次机会。刷新不可省略：否则旧的 TLB 翻译可能继续命中，后续访存不一定会重新设置内存中 PTE 的 `A`。遇到 `A=0` 的驻留页才选为牺牲页。

默认 QEMU 会在后续访问时由硬件置回 `A`。开启 Svade 时，对 `A=0` 的有效 PTE 访问改为触发缺页。此时只有当 PTE 仍是本窗口预期的用户可读写、不可执行叶表项时，`vm_pager_fault()` 才置回 `A`、刷新并重试；这条路径**不分配页框，也不读盘**。映射时预置 `D`，本章不做脏页跟踪，换出总是写整页。

换出时的顺序是：

1. 分配一个空槽，通过内核恒等映射取得牺牲页的物理地址，将 4 KiB 写入该槽。
2. **写成功后**记录 `backing[index] = slot + 1`，把牺牲页的 PTE 清为 0。
3. 对牺牲页 VA 执行 `sfence.vma va, zero`，然后 `page_free()`，减少驻留数。不能先释放页框，再让用户保留指向旧页框的翻译。

```c
pager->backing[index] = (unsigned int)slot + 1;
*pte = 0;
fence_page(anon_va(index));
page_free(frame);
--pager->resident;
++pager->swap_outs;
```

换入时先按同一配额取得页框。若 `backing` 非零，从对应槽把完整内容读入；成功后再建立 `U/R/W`、无 `X` 的 PTE 并刷新该 VA。最后释放旧槽并清零侧表。为新牺牲页申请槽发生在释放待换入旧槽**之前**，不能让新写入覆盖还未读出的内容。没有可用槽或磁盘报错时，本章明确停机，不假装一次空白映射就能恢复旧数据。

### 13.5　从用户程序制造压力，最后归还资源

在 [`source/user/paging.S`](learn/13-swap/source/user/paging.S) 编写 U 态测试，并在 [`source/user/hello.S`](learn/13-swap/source/user/hello.S) 中让线程 A 在释放互斥锁后调用它。线程 B 仍运行原来的互斥验证，不接触匿名窗口。没有增加系统调用或让内核替用户访问这些页。

1. 先向第 0 页写一个零，单独验证首次 store 缺页；其余页第一次触碰用 load。对每个 64 位字先检查零，再写 `((页号 + 1) << 32) | (页内字序号 + 1)`。不同页、不同位置都能区分。
2. 第 3 页填满时，第一次 Clock 扫描已清除第 1 页的 `A`，但还没换出第 1 页。此时再读它一次，使它在下一轮获得第二次机会。下一次选择的是第 2 页，不是第 1 页。
3. 六页全部写入后，再从第 0 页起读回每个字。共有 3,072 个字；任何错位或缺失都不会打印成功消息。

当最后一条引用该地址空间的线程退出，先切回内核页表，再执行 `vm_pager_destroy()`。它释放仍驻留的匿名页框和仍占用的交换槽，之后 `vm_space_destroy()` 才释放原来的固定用户页和页表。验收不只看一个计数器归零：还逐位数交换槽，并把页分配器的在用页总数与进入用户态之前的快照比较。

在 [`source/Makefile`](learn/13-swap/source/Makefile) 中让 `PAGING_DEMO` 同时传给 `kernel/user.c` 和 `user/hello.S`；启用时把 `paging.o` 按顺序链接到 `hello.o` 后面，入口仍为 `_user_start`。`PAGING_FAULT_TEST` 只改变分页测试程序，正常值为 `0`。开关取值不同的内核用不同的 `BUILD` 路径。

<a id="verify-ch13"></a>

### 13.6　启动并逐字节检查实际交换区

**动手练习：** 对照日志和 `evict_anon`，解释为什么负载完成、尚未清理时 `out - in = 3`，以及为什么这不能说明退出后泄漏了三个槽。第 17 章会用后续引入的基准接口改变预算。来宾读回成功但宿主发现盘面字节不对时，先检查 PPN 和扇区单位，而不是先更改负载。

```bash
make -C source BUILD=../build/ch13 CPUS=3 PAGING_DEMO=1 all
make -C source BUILD=../build/ch13 CPUS=3 PAGING_DEMO=1 qemu
```

等待 `[thread] shared address space reclaimed`，用 **Ctrl+A**、**X** 退出。线程 A 和 B 的退出顺序可以变化，状态都应为 `0x00`。在默认 QEMU 10.2.1 上本章得到：

```text
[paging] anonymous window armed; resident budget=3
[user] all anonymous words verified after paging
[paging] zero=6 in=6 out=9 peak=3 second-chance=12 access-faults=0
[paging] resident=0 slots=0; physical pages returned
```

再分别构建窗口越界和不可执行页两个负例：

```bash
make -C source BUILD=../build/ch13-guard CPUS=3 PAGING_FAULT_TEST=1 all
make -C source BUILD=../build/ch13-nx CPUS=3 PAGING_FAULT_TEST=2 all
set -o pipefail
python3 -B tests/ch13_paging.py build/ch13/kernel.elf \
  build/ch13-guard/kernel.elf build/ch13-nx/kernel.elf --svade \
  | tee evidence/ch13/paging-regression.log
```

脚本给临时镜像预置第 12 章的文件和独立的交换区哨兵。启动真实内核后，检查所有变化的交换槽是否包含逐字节吻合的用户页，确认文件区和测试扇区完全不变。它没有使用手工实验的 `build/ch13/disk.img`。

| 用例                          | 实测结果                                                                                         |
| ----------------------------- | ------------------------------------------------------------------------------------------------ |
| 默认 CPU 完整分页             | 6 次按需零页，9 次换出、6 次换入，峰值 3 页；磁盘上 4 个被写过的槽都是真实页图样，退出时占用为 0 |
| `--svade`                   | 仍通过完整读回；另有 1 次 `A=0` 的驻留页缺页由软件处理                                         |
| 读 `0x20016000`             | `scause=13`，`stval=0x20016000`，不建立映射，镜像不变                                        |
| 跳转到已映射的 `0x20010000` | `scause=12`，`stval=0x20010000`，没有当作可恢复的读写缺页，镜像不变                          |

如果本机 QEMU 不支持 `svade` CPU 属性，去掉 `--svade` 仍可运行其余三组。复跑第 11、12 章的逐字节回归时，必须先禁用分页演示，避免有意写入的交换数据改变旧测试的镜像预期：

```bash
make -C source BUILD=../build/ch13-disk-only CPUS=3 FS_DEMO=0 PAGING_DEMO=0 all
python3 -I tests/ch11_disk.py build/ch13-disk-only/kernel.elf
make -C source BUILD=../build/ch13-fs-only CPUS=3 FS_DEMO=1 PAGING_DEMO=0 all
python3 -B tests/ch12_fs.py build/ch13-fs-only/kernel.elf
```

### 13.7　用 GDB 验证页表变化及原指令重试

两个终端分别运行：

```bash
make -C source BUILD=../build/ch13 CPUS=3 GDB_PORT=12313 qemu-gdb
gdb-multiarch -q build/ch13/kernel.elf
```

匿名窗口所在的 Sv39 路径经过根表索引 0、次级表索引 256；叶表中第 0、1 页对应索引 16、17。用它们观察页框释放之前和换入之后的 PTE。最后一次 `finish` 仍停在 S 态，先在这里检查内核可见的页表；进 U 态后只比较 PC。

```gdb
set logging file evidence/ch13/gdb-paging.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12313
hbreak *swap_write
continue
p/x $scause
p/x $stval
p/d $a0
x/2gx $a1
set $victim = $a1
set $root = 'user.c'::current->space->root
set $l1 = (unsigned long *)(($root[0] >> 10) << 12)
set $l0 = (unsigned long *)(($l1[256] >> 10) << 12)
p/x $l0[16]
hbreak *page_free if $a0 == $victim
continue
p/x $l0[16]
disable 2
continue
p/x $stval
p/d $a0
x/2gx $a1
p/x $l0[17]
disable 1
hbreak *swap_read
continue
p/x $stval
p/d $a0
set $dest = $a1
set $retry = $sepc
x/2gx $dest
finish
x/2gx $dest
disable 3
finish
p/x $l0[16]
hbreak *$retry
continue
p/x $pc
p/x $retry
detach
set logging enabled off
quit
```

实测第一次换出是因读取 `0x20013000`，牺牲页第一个字为 `0x0000000100000001`，即第 0 页；进入 `page_free()` 时它的 PTE 已是 0。第二次换出的第一个字为 `0x0000000300000001`，证明绕过了再次访问的第 1 页。随后 `swap_read(0, ...)` 把清零的新缓冲区恢复为第 0 页的图样，PTE 重新有效。最后 U 态 PC 与记录下的 `sepc` 同为 `0x20000104`，说明没有跳过缺页的 `ld`。脱离 GDB 后等线程回收，再退出 QEMU。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch14"></a>

## 第 14 章　系统调用 ABI 扩展、用户内存检查与文件权限

> **动手入口：** [本章源码](learn/14-file-abi/) · [手动验收](#verify-ch14) · 自动验收 `python3 scripts/learn.py verify 14`。先想一想：内核为什么不能把用户指针当普通 C 指针？

第 12 章用内核直接调用 CortexFS，调用者提供可信的 UID 和内核缓冲区。现在把文件操作接到 U 态 `ecall`：内核从当前任务取得 UID，先检查从寄存器收到的名字和缓冲区，再让 CortexFS 检查 inode 权限。两条任务仍共享同一张用户页表，但使用不同的 UID 和文件描述符表。这验证的是内核按调用任务检查文件权限，而不是任务间的内存隔离：已经读入共享地址空间的数据不受 inode 权限保护。

### 14.1　扩展 ABI，不改原有调用编号

```bash
mkdir -p evidence/ch14
```

顺做时按正文实现，需要补齐时可[对照第 14 章差异](#reference-patches)。跳章时直接用[本章源码](learn/14-file-abi/)进入验收；下文源码链接指向当前章目录。

在 [`source/abi/syscall.h`](learn/14-file-abi/source/abi/syscall.h) 增加下面四个编号。`putchar`、`exit`、`yield` 和两个 mutex 调用仍使用 1 到 5；未知编号仍返回 `-ENOSYS`（`-38`）。新调用把编号放在 `a7`，按顺序用 `a0` 到 `a2` 传入参数；通过 `a0` 返回结果或有符号的负错误码。陷阱返回时仍保留其他整数寄存器。

| `a7` | 调用      | `a0`                     | `a1`                                     | `a2`     | 成功结果                     |
| ------ | --------- | -------------------------- | ------------------------------------------ | ---------- | ---------------------------- |
| 6      | `open`  | NUL 结尾的根目录文件名地址 | `ABI_O_READ=1`、`ABI_O_WRITE=2` 或两者 | 不使用     | 文件描述符                   |
| 7      | `read`  | 文件描述符                 | 目标用户缓冲区地址                         | 最大字节数 | 实际读取的字节数，EOF 返回 0 |
| 8      | `write` | 文件描述符                 | 源用户缓冲区地址                           | 字节数     | 完成替换的字节数             |
| 9      | `close` | 文件描述符                 | 不使用                                     | 不使用     | 0                            |

`open` 只打开现有文件，不创建文件，也不隐式截断。名字最长 27 字节（另加一个 NUL）；每次读写最多 4,096 字节。`read` 从该描述符自己的游标开始并按实际读出的字节数前进。`write` 沿用第 12 章的**整文件替换**语义，不是 POSIX 的按游标写入；写成功后读游标归零，写入 0 字节会把文件截为空。0、1、2 留作后续终端 ABI，不在本章的文件描述符表内。

编号、标志、描述符和长度都先按寄存器的完整 64 位值检查，再缩成内部类型。比如 `0x100000003` 不应被截断成有效描述符 3。

### 14.2　由内核记录 UID 和已打开文件

在 [`source/kernel/user.c`](learn/14-file-abi/source/kernel/user.c) 中给每条任务加入一个 `struct file_table`。`thread_init()` 为 A 记录 UID 1000，为 B 记录 UID 1001。U 态不传 UID；即使用户在 `open` 未使用的 `a2` 里填了 1000，内核也仍按调用任务的 UID 判断权限。

[`source/kernel/file_syscall.h`](learn/14-file-abi/source/kernel/file_syscall.h) 为每条任务提供 4 个描述符（3 至 6）。每项记录名字、读写标志和读游标，`flags == 0` 表示空位。新描述符取得最低的空位，游标从 0 开始。关闭只清该任务的表项，退出时清所有表项；在没有删除、改名或链接的 CortexFS v1 中，保存已经验证的名字就足以定位文件。

在 [`source/fs/fs.c`](learn/14-file-abi/source/fs/fs.c) 把原有的 owner/other 模式检查复用于 `fs_check_access()`。`open` 先把名字安全地复制到内核，用 `table->uid` 检查 inode 是否允许**全部**请求的权限，成功后才分配描述符。`read` 和 `write` 还要检查描述符本身的打开方式，CortexFS 在实际读写时继续用同一 UID 检查 inode。即便所有者有权写文件，也不能拿仅以读模式打开的描述符来写。

| 文件              | inode 所有者和模式 | A（UID 1000）       | B（UID 1001）             |
| ----------------- | ------------------ | ------------------- | ------------------------- |
| `notes.bin`     | 1000 / `0600`    | 可以读写            | `open` 申请读或写均拒绝 |
| `public.txt`    | 1000 / `0644`    | 可以读写            | 可读，申请写或读写均拒绝  |
| `roundtrip.bin` | 1000 / `0600`    | 用新 ABI 写入并读回 | 申请写拒绝                |

前两个文件由第 12 章的启动实验准备，第三个是本章的专用目标。在 `FILE_DEMO=1` 时由内核创建缺失的空 `roundtrip.bin`；已有文件必须具有预期所有者和模式，不由启动代码重写。`FILE_DEMO` 默认跟随 `FS_DEMO`；关闭演示不移除这四个调用。

### 14.3　复制用户内存前逐页检查

不能把 `a0` 或 `a1` 强制转换成 C 指针，直接在 S 态解引用它。在 [`source/mm/vm.c`](learn/14-file-abi/source/mm/vm.c) 增加 `vm_user_range_ok()`、`vm_copyin()`、`vm_copyout()` 和 `vm_copyinstr()`，使用当前任务的页表。它们不置 `sstatus.SUM`，而是检查叶 PTE 后，经内核恒等映射访问该页框。

先验证非空范围在 Sv39 的低规范地址区内。`USER_VA_TOP = 1UL << 38` 是上界，不含该地址。下面的减法在 `addr` 已小于上界时才求值，不会先计算可能回绕的 `addr + len`：

```c
if (len == 0) {
    return 1;
}
if (addr >= USER_VA_TOP || len > USER_VA_TOP - addr) {
    return 0;
}
```

然后逐页查询当前地址空间的叶 PTE，不只检查缓冲区首地址：

- 读用户内存（名字、`write` 的源数据）要求 `V/U/R`；写用户内存（`read` 的目标）另要 `W`。有效 PTE 还必须指向内核恒等映射的 RAM 页框。内核 RAM 即使被映射为可读写，如果没有 `U` 也不能用作用户缓冲区。用户代码可读但不可作写入目标。
- 无效 PTE 一般不合法。只有开启分页且地址落在第 13 章明确保留的匿名窗口时，无效 PTE 才代表可按需建立的用户读写页。范围检查只确认这个逻辑权限，不先换入整段。
- 真正复制每一段时才解析当前页；对合法的缺页调用 `vm_pager_fault()`，然后重新检查 PTE。使用内核别名不会让硬件为用户 PTE 更新访问位，所以复制过程显式按需置 `A`，写入时也置 `D`。进入下一页前不缓存旧页框地址：下一次换入可能让它被 Clock 回收。

`vm_copyinstr()` 不先要求整个 28 字节范围可访问。它逐页扫描，遇到第一个 NUL 就结束：名字可以刚好在保护页前结束。检查满 28 字节还没有结束返回 `-ENAMETOOLONG`；若在找到 NUL 前先碰到不可读的页，则返回 `-EFAULT`。

本章仍只在 hart 0 运行用户任务；处理 `ecall` 时本 hart 不切换任务，其他 hart 也不在运行该地址空间。这是“先检查范围，再复制”能安全复用的前提，不是多核并行下的页框固定机制。

### 14.4　用内核缓冲区连接文件系统与用户内存

在 [`source/kernel/file_syscall.c`](learn/14-file-abi/source/kernel/file_syscall.c) 实现新调用。供 CortexFS 使用的是内核栈上的文件名副本和静态的 4 KiB 数据缓冲区，不是用户虚拟地址。`user_syscall()` 只将这四个调用分发到这里，最后仍返回 trap 层算好的 `next_pc`。

| 调用      | 执行顺序                                                                                                                     |
| --------- | ---------------------------------------------------------------------------------------------------------------------------- |
| `open`  | 检查 flags → `copyinstr` → 按任务 UID 检查 inode → 设置描述符                                                           |
| `read`  | 检查描述符、读模式、长度 → 预检**请求的整个目标范围** → `fs_read` 到内核缓冲区 → 只复制实际读取的字节 → 前进游标 |
| `write` | 检查描述符、写模式、长度 → `copyin` 完整源范围 → `fs_write` → 成功后游标归零                                          |
| `close` | 检查描述符有效 → 清空该项的占用标志                                                                                         |

为什么 `read` 要先预检整段？例如从共享页末尾 `0x20004ffc` 读 8 字节，前 4 字节在页内，后 4 字节落入保护页。这个调用应该在文件 I/O 和用户复制前失败，让前 4 字节和文件游标保持原样，而不是把前 4 字节写完才报错。相反，向 `0x20010ff8` 读取 32 字节也会跨页，但两页都属于匿名窗口，允许换入后复制。预检防止权限或地址错误导致的部分写入，不承诺复制的原子性：若实际复制时后续页无法换入，前面已复制的字节不会回滚，文件游标仍不前进。

`fs_check_access()` 和数据操作返回的是内核文件系统自己的错误，不直接穿透 ABI。例如 `FS_ERR_DENIED` 转换为 `-EACCES`，而不是把它的内部数值 `-5` 当成 ABI 的 I/O 错误。

| ABI 错误                                  | 例子                                               |
| ----------------------------------------- | -------------------------------------------------- |
| `-EBADF`（`-9`）                      | 失效或未打开的描述符、用只读描述符请求写入         |
| `-EACCES`（`-13`）                    | 请求的打开权限不符合 inode，或文件层重新检查时拒绝 |
| `-EFAULT`（`-14`）                    | 内核地址、非规范地址、未映射保护页、只读的输出页   |
| `-EINVAL`（`-22`）                    | 未知打开标志、超出单次 I/O 限制、无效名字          |
| `-EMFILE`（`-24`）                    | 当前任务的四个描述符已用完                         |
| `-ENAMETOOLONG`（`-36`）              | 已读取 28 字节却没有找到 NUL                       |
| `-ENOENT` / `-EIO`（`-2` / `-5`） | 文件不存在 / 文件层 I/O 失败                       |

<a id="verify-ch14"></a>

### 14.5　用真实 U 态调用验收

**动手练习：** 找出 `file_read` 的目标检查和成功时的偏移更新；在 `file_test.c` 定位拒绝复制后不会吞掉下一段数据的用例，区分 `EFAULT`（内存）与 `EACCES`（文件权限）。若来宾 panic 而非返回 ABI 错误，先定位绕过用户范围检查的路径。

在 [`source/user/file_test.c`](learn/14-file-abi/source/user/file_test.c) 中用 freestanding C 编写测试。`syscall3()` 用固定寄存器变量传参，`ecall` 带 `memory` clobber，以免编译器把缓冲区读写移过调用。Make 将 `file_test.o` 放在用户链接列表中，`user.ld` 把其 `.text` 和只读数据一起装入现有的用户代码页；测试的可写局部变量仍在各自的用户栈上。

- A 先用只读描述符检查 `notes.bin`。用内核 RAM、只读代码页、非规范地址和跨保护页地址作输出都应失败；随后一次合法读取必须仍从文件偏移 0 开始。开启分页时，合法输出跨两个匿名页，打开 `roundtrip.bin` 的名字也跨页。空文件时通过 `write` 写入前 32 字节的样本，再读回；重启后已有文件则直接读取验证，不重写样本。源缓冲区指向内核 RAM 或跨保护页的写入请求必须被拒绝。
- B 尝试用额外参数冒充 UID 1000，不能打开 `notes.bin`。B 能读 `public.txt`，但不能以写方式打开它，也不能用只读描述符写。两次打开公共文件，游标互不干扰。用满四个描述符、关闭再查旧描述符，也要得到对应的错误码。

测试失败时把出错的 `CHECK` 所在行号作为该任务的退出状态；串口以十六进制输出。正常应看到两个任务的 `status=0x00` 和 `[thread] shared address space reclaimed`，两条退出记录的先后顺序不限。

```bash
make -C source BUILD=../build/ch14 CPUS=3 all
make -C source BUILD=../build/ch14 CPUS=3 qemu
```

用 `build/ch14/disk.img` 的独立实验镜像。首次空镜像会创建 `roundtrip.bin`，在 QEMU 退出后保留文件。看到线程回收后按 **Ctrl+A**、**X** 退出，再执行同一个 `qemu` 命令可观察已有镜像重新挂载。不要让镜像指向宿主机的真实块设备。

运行宿主机回归可同时验证分页和固定页模式。脚本在临时镜像中预置上一章文件，逐字节核对新增文件的目录项、inode 和 32 字节数据，确认原来两个文件及文件区的其他字节不变：

```bash
make -C source BUILD=../build/ch14-pinned CPUS=3 PAGING_DEMO=0 all
set -o pipefail
python3 -B tests/ch14_files.py build/ch14/kernel.elf \
  --pinned-kernel build/ch14-pinned/kernel.elf \
  | tee evidence/ch14/file-syscalls.log
```

在 QEMU 10.2.1 上，首启、同镜像重启和关闭分页这三组均通过。分页模式观察到系统调用期间额外的换入，退出时槽和页框仍全部回收；关闭分页时交换区字节没有改变。用本章代码复跑第 11 至 13 章时，在各自的构建命令额外设置 `FILE_DEMO=0`，并保留各章所需的 `PAGING_DEMO`、`PAGING_FAULT_TEST` 和 `FS_DEMO` 设置，避免新演示修改旧用例的镜像预期。

### 14.6　用 GDB 比较被拒绝和合法的调用

启动 QEMU 的终端与另一个终端分别运行：

```bash
make -C source BUILD=../build/ch14 CPUS=3 GDB_PORT=12314 qemu-gdb
gdb-multiarch -q build/ch14/kernel.elf
```

第一次跟踪带有额外 UID 参数的 `open`。在 `file_syscall` 的 C 函数入口，`a0` 指向内核文件表，`a3` 是调用号，`a4` 指向陷阱帧保存的参数。`finish` 回到 `user_syscall`，实际返回 `-13`：内核看到的 UID 是 1001，不是用户寄存器中的 1000。

```gdb
set logging file evidence/ch14/gdb-file-syscalls.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12314
hbreak *file_syscall if $a3 == 6 && ((unsigned long *)$a4)[2] == 1000
continue
p ((struct file_table *)$a0)->uid
p/d ((unsigned long *)$a4)[1]
p/d ((unsigned long *)$a4)[2]
finish
detach
set logging enabled off
quit
```

第一次脱离 GDB 后，等串口出现线程回收信息，再退出并重新启动 QEMU 与 GDB。第二次独立跟踪 A，不依赖两条任务的调度先后。被拒绝的 `read` 请求向 `0x20004ffc` 复制 8 字节，`vm_user_range_ok` 返回 0。继续 `finish` 到 `user_syscall` 时看到 `-14`；本章编译产物中间有一个内联帧，需再 `finish` 两次。接着观察合法的 32 字节跨页读取，在 `swap_read` 停点通过栈回溯看到 `vm_copyout → copy_user → user_chunk → vm_pager_fault → swap_read`。

```gdb
set logging file evidence/ch14/gdb-file-syscalls.log
set logging overwrite off
set logging enabled on
target remote 127.0.0.1:12314
hbreak *vm_user_range_ok if $a2 == 0x20004ffc && $a3 == 8 && $a4 == 1
continue
p/x $a2
p/d $a3
finish
finish
finish
disable 1
hbreak *vm_copyout if $a2 == 0x20010ff8
continue
p/x $a2
p/d $a4
x/8bx $a3
disable 2
hbreak *swap_read
continue
p/d $a0
bt 7
detach
set logging enabled off
quit
```

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

# 第五篇　Shell、验收与性能

<a id="lab-ch15"></a>

## 第 15 章　终端、自研 Shell 与磁盘 ELF 加载

> **动手入口：** [本章源码](learn/15-disk-elf/) · [手动验收](#verify-ch15) · 自动验收 `python3 scripts/learn.py verify 15`。先想一想：不重新链接内核，怎么运行另一个程序？

第十四章接通了 CortexFS 的文件调用。本章在串口上提供一个可交互的 S 态 Shell，通过 `ls` 查看磁盘目录、`cat` 读取文本、`run` 加载独立 ELF。程序在 U 态运行，退出后回到同一个提示符，可以再次从磁盘加载。Shell 本身留在 S 态，后续可以再用相同的加载机制启动用户态 Shell。

### 15.1　约定交互

```bash
mkdir -p evidence/ch15
```

| 命令           | 行为                                                    |
| -------------- | ------------------------------------------------------- |
| `help`       | 打印本章命令                                            |
| `ls`         | 列出 CortexFS 根目录的文件名                            |
| `cat 文件名` | 以访客身份读取文件                                      |
| `run 文件名` | 同样检查读取权限，加载受限格式的 RV64 ELF，并报告退出码 |
| `quit`       | 停止 Shell，QEMU 仍由宿主退出                           |

本章只接受不带空格的根目录文件名。以专用构建参数 `SHELL_DEMO=1` 进入 Shell。第十四章的文件和换页验收仍使用原来模式。

### 15.2　打开 UART 接收并枚举根目录

在 `source/drivers/uart.h` 加入 `int uart_getc(void);`，在 `source/drivers/uart.c` 末尾加入：

```c
int uart_getc(void)
{
    if ((uart0[UART_LSR] & 1u) == 0) {
        return -1;
    }
    return uart0[UART_THR];
}
```

16550 在 `DLAB=0` 时从偏移 0 读接收保持寄存器，向偏移 0 写发送保持寄存器。读之前检查线路状态寄存器的第 0 位，避免无输入时误读。 [QEMU virt 平台文档](https://www.qemu.org/docs/master/system/riscv/virt.html)

在 `source/fs/fs.h` 加入 `int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1]);`，在 `source/fs/fs.c` 末尾加入：

```c
int fs_next_name(unsigned int *cursor, char name[FS_NAME_MAX + 1])
{
    if (!mounted || cursor == 0 || name == 0) {
        return FS_ERR_INVALID;
    }
    while (*cursor < INODE_COUNT) {
        const struct fs_dirent *entry = &root[(*cursor)++];
        if (entry->inode_no != 0) {
            copy_bytes((uint8_t *)name, (const uint8_t *)entry->name,
                       FS_NAME_MAX + 1);
            return 1;
        }
    }
    return 0;
}
```

枚举只返回文件名。实际读取内容时仍走 `fs_read` 的 inode 权限检查，因此列得出文件名也可能读不到内容。

### 15.3　从 CortexFS 加载受限 ELF64

本章 ELF 必须是小端 RV64 的 `ET_EXEC`，恰有两个页对齐的 `PT_LOAD`，一个代码段（RX）和一个数据段（RW）。两者分别位于 `USER_TEXT_VA` 与 `USER_SHARED_VA`，单段最多占一页。检查 ELF 头、文件范围、装载地址和权限之后，读取每个段的 `p_filesz`，页内剩余区域保留分配器的零值。入口必须位于文件中有内容的 RX 段内。这里仍使用本书的固定用户虚拟地址，ELF 文件名与磁盘镜像才是实际运行时的输入。 [ELF gABI 程序头规范](https://gabi.xinuos.com/elf/08-pheader.html)

**新增 `source/kernel/elf_load.h`**

```c
#ifndef CORTEX_KERNEL_ELF_LOAD_H
#define CORTEX_KERNEL_ELF_LOAD_H

#include <stdint.h>

enum { ELF_INVALID = -20, ELF_NO_MEMORY = -21 };

struct loaded_elf {
    unsigned long *root;
    unsigned long entry;
    unsigned long stack_top;
};

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image);
void elf_release(struct loaded_elf *image);

#endif
```

**新增 `source/kernel/elf_load.c`**

```c
#include "elf_load.h"
#include "../fs/fs.h"
#include "../mm/page.h"
#include "../mm/vm.h"

enum { ELF_EXEC = 2, ELF_RISCV = 243, ELF_LOAD = 1 };
enum { ELF_X = 1, ELF_W = 2, ELF_R = 4 };

struct elf_header {
    unsigned char ident[16];
    uint16_t type, machine;
    uint32_t version;
    uint64_t entry, phoff, shoff;
    uint32_t flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

struct elf_segment {
    uint32_t type, flags;
    uint64_t offset, va, pa, filesz, memsz, align;
};

_Static_assert(sizeof(struct elf_header) == 64, "ELF64 header");
_Static_assert(sizeof(struct elf_segment) == 56, "ELF64 program header");

static int read_exact(const char *name, uint32_t uid, uint64_t offset,
                      void *dest, uint32_t len)
{
    int n = fs_read(name, uid, (uint32_t)offset, dest, len);
    return n < 0 ? n : (uint32_t)n == len ? FS_OK : ELF_INVALID;
}

static int valid_header(const struct elf_header *h, uint32_t size)
{
    return h->ident[0] == 0x7f && h->ident[1] == 'E' &&
           h->ident[2] == 'L' && h->ident[3] == 'F' &&
           h->ident[4] == 2 && h->ident[5] == 1 && h->ident[6] == 1 &&
           h->type == ELF_EXEC && h->machine == ELF_RISCV && h->version == 1 &&
           h->ehsize == sizeof(*h) && h->phentsize == sizeof(struct elf_segment) &&
           h->phnum == 2 && h->phoff >= sizeof(*h) &&
           h->phoff <= size && 2 * sizeof(struct elf_segment) <= size - h->phoff;
}

static int valid_segment(const struct elf_segment *p, uint32_t size)
{
    return p->type == ELF_LOAD && p->align == PAGE_SIZE &&
           (p->va & (PAGE_SIZE - 1)) == 0 &&
           (p->offset & (PAGE_SIZE - 1)) == 0 &&
           p->memsz > 0 && p->memsz <= PAGE_SIZE && p->filesz <= p->memsz &&
           p->offset <= size && p->filesz <= size - p->offset;
}

int elf_load(const char *name, uint32_t uid, struct loaded_elf *image)
{
    struct fs_info info;
    int rc = fs_stat(name, &info);
    if (rc != FS_OK) {
        return rc;
    }
    rc = fs_check_access(name, uid, FS_ACCESS_READ);
    if (rc != FS_OK) {
        return rc;
    }

    struct elf_header h;
    rc = read_exact(name, uid, 0, &h, sizeof(h));
    if (rc != FS_OK) {
        return rc;
    }
    if (!valid_header(&h, info.size)) {
        return ELF_INVALID;
    }

    struct elf_segment segments[2];
    rc = read_exact(name, uid, h.phoff, segments, sizeof(segments));
    if (rc != FS_OK) {
        return rc;
    }
    const struct elf_segment *code = 0;
    const struct elf_segment *data = 0;
    for (unsigned int i = 0; i < 2; ++i) {
        const struct elf_segment *p = &segments[i];
        if (!valid_segment(p, info.size)) {
            return ELF_INVALID;
        }
        if (p->va == USER_TEXT_VA && p->flags == (ELF_R | ELF_X) && code == 0) {
            code = p;
        } else if (p->va == USER_SHARED_VA && p->flags == (ELF_R | ELF_W) &&
                   data == 0) {
            data = p;
        } else {
            return ELF_INVALID;
        }
    }
    if (code == 0 || data == 0 || (h.entry & 1) != 0 ||
        h.entry < code->va || h.entry - code->va >= code->filesz) {
        return ELF_INVALID;
    }

    void *pages[3] = {0, 0, 0};
    for (unsigned int i = 0; i < 3; ++i) {
        pages[i] = page_alloc();
        if (pages[i] == 0) {
            rc = ELF_NO_MEMORY;
            goto failed;
        }
    }
    rc = read_exact(name, uid, code->offset, pages[0], (uint32_t)code->filesz);
    if (rc != FS_OK) {
        goto failed;
    }
    if (data->filesz != 0) {
        rc = read_exact(name, uid, data->offset, pages[1], (uint32_t)data->filesz);
        if (rc != FS_OK) {
            goto failed;
        }
    }

    image->root = vm_space_create();
    vm_space_map_user(image->root, USER_TEXT_VA, pages[0], 1);
    vm_space_map_user(image->root, USER_SHARED_VA, pages[1], 0);
    vm_space_map_user(image->root, USER_STACK_A_VA, pages[2], 0);
    image->entry = h.entry;
    image->stack_top = USER_STACK_A_VA + PAGE_SIZE;
    __asm__ volatile ("fence.i" ::: "memory");
    return FS_OK;

failed:
    for (unsigned int i = 0; i < 3; ++i) {
        if (pages[i] != 0) {
            page_free(pages[i]);
        }
    }
    return rc;
}

void elf_release(struct loaded_elf *image)
{
    vm_activate(0);
    vm_space_unmap_stack(image->root, USER_STACK_A_VA);
    vm_space_destroy(image->root);
    image->root = 0;
}
```

加载期间通过物理页的恒等映射复制字节，U 态则通过新的用户映射访问。返回后先切回内核根表、再撤销栈页，最后由既有 `vm_space_destroy` 释放剩余的代码页、数据页和私有页表。

### 15.4　实现终端和可返回的 U 态调用

**新增 `source/kernel/shell.h`**

```c
#ifndef CORTEX_KERNEL_SHELL_H
#define CORTEX_KERNEL_SHELL_H

struct trap_frame;

_Noreturn void shell_run(void);
int shell_user_active(void);
unsigned long shell_user_trap(struct trap_frame *frame, unsigned long cause,
                              unsigned long pc);

#endif
```

**新增 `source/kernel/shell.c`**

```c
#include "shell.h"
#include "elf_load.h"
#include "panic.h"
#include "trap.h"
#include "../abi/syscall.h"
#include "../drivers/uart.h"
#include "../fs/fs.h"
#include "../mm/vm.h"

enum { LINE_MAX = 64, VISITOR_UID = 1001 };
static int app_running;

extern unsigned long shell_enter(unsigned long entry, unsigned long stack_top);
extern void shell_user_return(void);

static void put_byte(char ch)
{
    if (ch == '\n') {
        uart_putc('\r');
    }
    uart_putc(ch);
}

static int read_line(char line[LINE_MAX])
{
    static int skip_lf;
    unsigned int len = 0;
    int overflow = 0;

    for (;;) {
        int ch = uart_getc();
        if (ch < 0) {
            continue;
        }
        if (skip_lf) {
            skip_lf = 0;
            if (ch == '\n') {
                continue;
            }
        }
        if (ch == '\r' || ch == '\n') {
            skip_lf = ch == '\r';
            line[len] = '\0';
            put_byte('\n');
            return overflow ? -1 : 0;
        }
        if (ch == '\b' || ch == 127) {
            if (len > 0 && !overflow) {
                --len;
                uart_puts("\b \b");
            }
        } else if (ch >= 32 && ch <= 126) {
            if (len + 1 < LINE_MAX && !overflow) {
                line[len++] = (char)ch;
                uart_putc((char)ch);
            } else {
                overflow = 1;
            }
        }
    }
}

static int equal(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static void print_error(int rc)
{
    if (rc == FS_ERR_NOT_FOUND) {
        uart_puts("file not found\n");
    } else if (rc == FS_ERR_DENIED) {
        uart_puts("permission denied\n");
    } else if (rc == ELF_INVALID) {
        uart_puts("invalid ELF\n");
    } else if (rc == ELF_NO_MEMORY) {
        uart_puts("out of memory\n");
    } else {
        uart_puts("file operation failed\n");
    }
}

static void list_files(void)
{
    unsigned int cursor = 0;
    char name[FS_NAME_MAX + 1];
    int rc;
    while ((rc = fs_next_name(&cursor, name)) > 0) {
        uart_puts(name);
        put_byte('\n');
    }
    if (rc < 0) {
        print_error(rc);
    }
}

static void cat_file(const char *name)
{
    char buf[128];
    uint32_t offset = 0;
    for (;;) {
        int n = fs_read(name, VISITOR_UID, offset, buf, sizeof(buf));
        if (n <= 0) {
            if (n < 0) {
                print_error(n);
            }
            return;
        }
        for (int i = 0; i < n; ++i) {
            put_byte(buf[i]);
        }
        offset += (uint32_t)n;
    }
}

static void run_file(const char *name)
{
    static const char hex[] = "0123456789abcdef";
    struct loaded_elf image;
    int rc = elf_load(name, VISITOR_UID, &image);
    if (rc != FS_OK) {
        print_error(rc);
        return;
    }

    uart_puts("[shell] loaded from disk: ");
    uart_puts(name);
    put_byte('\n');
    vm_activate(image.root);
    app_running = 1;
    unsigned int status = shell_enter(image.entry, image.stack_top) & 0xffu;
    app_running = 0;
    elf_release(&image);
    uart_puts("[shell] exit=0x");
    uart_putc(hex[status >> 4]);
    uart_putc(hex[status & 15u]);
    put_byte('\n');
}

int shell_user_active(void)
{
    return app_running;
}

unsigned long shell_user_trap(struct trap_frame *frame, unsigned long cause,
                              unsigned long pc)
{
    if (cause == 8 && frame->a[7] != ABI_SYS_EXIT) {
        if (frame->a[7] == ABI_SYS_PUTCHAR) {
            put_byte((char)(frame->a[0] & 0xffu));
            frame->a[0] = 0;
        } else {
            frame->a[0] = (unsigned long)-ABI_ENOSYS;
        }
        return pc + 4;
    }

    if (cause != 8) {
        uart_puts("[shell] user trap\n");
        frame->a[0] = 0x80;
    }
    frame->from_user = 0;
    __asm__ volatile ("csrc sstatus, %0\n\tcsrs sstatus, %1"
                      :: "r"(0x22ul), "r"(0x100ul) : "memory");
    return (unsigned long)shell_user_return;
}

_Noreturn void shell_run(void)
{
    char line[LINE_MAX];
    int mounted = fs_mount();
    KASSERT(mounted == FS_OK || mounted == FS_FORMATTED);
    uart_puts("[shell] CortexFS ready\n");

    for (;;) {
        uart_puts("cortex> ");
        if (read_line(line) != 0) {
            uart_puts("line too long\n");
            continue;
        }
        char *verb = line;
        while (*verb == ' ') {
            ++verb;
        }
        if (*verb == '\0') {
            continue;
        }
        char *arg = verb;
        while (*arg != '\0' && *arg != ' ') {
            ++arg;
        }
        if (*arg != '\0') {
            *arg++ = '\0';
        }
        while (*arg == ' ') {
            ++arg;
        }
        char *end = arg;
        while (*end != '\0' && *end != ' ') {
            ++end;
        }
        char *rest = end;
        while (*rest == ' ') {
            ++rest;
        }
        if (*rest != '\0') {
            uart_puts("expected one file name\n");
            continue;
        }
        *end = '\0';

        if (equal(verb, "help") && *arg == '\0') {
            uart_puts("help | ls | cat NAME | run NAME | quit\n");
        } else if (equal(verb, "ls") && *arg == '\0') {
            list_files();
        } else if (equal(verb, "cat") && *arg != '\0') {
            cat_file(arg);
        } else if (equal(verb, "run") && *arg != '\0') {
            run_file(arg);
        } else if (equal(verb, "quit") && *arg == '\0') {
            uart_puts("[shell] stopped\n");
            for (;;) {
                __asm__ volatile ("wfi");
            }
        } else {
            uart_puts("unknown command or bad arguments\n");
        }
    }
}
```

在 `source/kernel/trap_entry.S` 末尾追加。保存 Shell 调用者的寄存器后直接复用 `user_enter`，其记录下来的内核 SP 正是这个保存区。用户退出时，S 态陷阱返回路径将同一个 SP 带回 `shell_user_return`，最后以 `a0` 的退出值返回 C。

```asm
    .globl shell_enter
    .type shell_enter, @function
shell_enter:
    addi    sp, sp, -128
    sd      ra,   0(sp)
    sd      s0,   8(sp)
    sd      s1,  16(sp)
    sd      s2,  24(sp)
    sd      s3,  32(sp)
    sd      s4,  40(sp)
    sd      s5,  48(sp)
    sd      s6,  56(sp)
    sd      s7,  64(sp)
    sd      s8,  72(sp)
    sd      s9,  80(sp)
    sd      s10, 88(sp)
    sd      s11, 96(sp)
    sd      gp, 104(sp)
    sd      tp, 112(sp)
    li      a2, 0
    tail    user_enter
    .size shell_enter, . - shell_enter

    .globl shell_user_return
    .type shell_user_return, @function
shell_user_return:
    ld      ra,   0(sp)
    ld      s0,   8(sp)
    ld      s1,  16(sp)
    ld      s2,  24(sp)
    ld      s3,  32(sp)
    ld      s4,  40(sp)
    ld      s5,  48(sp)
    ld      s6,  56(sp)
    ld      s7,  64(sp)
    ld      s8,  72(sp)
    ld      s9,  80(sp)
    ld      s10, 88(sp)
    ld      s11, 96(sp)
    ld      gp, 104(sp)
    ld      tp, 112(sp)
    addi    sp, sp, 128
    ret
    .size shell_user_return, . - shell_user_return
```

在 `source/kernel/trap.c` 引入 `"shell.h"`，在原有 U 态 `ecall` 分支之前加入：

```c
    if (frame->from_user != 0 && shell_user_active()) {
        unsigned long resume_pc = shell_user_trap(frame, cause, pc);
        __asm__ volatile ("csrw sepc, %0" :: "r"(resume_pc) : "memory");
        return;
    }
```

此模式只开放应用程序所需的 `putchar` 和 `exit`，其他调用返回 `-ENOSYS`。应用异常如果已经委托到 S 态，则用状态 `0x80` 返回 Shell。启动前的三次 S 态定时器自检保持原样，Shell 模式不启动用户抢占定时器。

### 15.5　构建独立磁盘程序

**新增 `source/user/disk_app.S`**

```asm
#include "../abi/syscall.h"
    .section .text.app, "ax", @progbits
    .globl _disk_start
_disk_start:
    lla     t0, initial
    ld      t1, 0(t0)
    li      t2, 42
    bne     t1, t2, .Lbad
    lla     t0, zeroed
    ld      t1, 0(t0)
    bnez    t1, .Lbad
    sd      t2, 0(t0)

    lla     s0, message
.Lprint:
    lbu     a0, 0(s0)
    beqz    a0, .Lok
    li      a7, ABI_SYS_PUTCHAR
    ecall
    addi    s0, s0, 1
    j       .Lprint
.Lok:
    li      a0, 7
    j       .Lexit
.Lbad:
    li      a0, 1
.Lexit:
    li      a7, ABI_SYS_EXIT
    ecall
.Lhang:
    j       .Lhang

    .section .rodata.app, "a", @progbits
message:
    .asciz  "[disk-app] data and bss OK\n"

    .section .data.app, "aw", @progbits
    .balign 8
initial:
    .dword 42

    .section .bss.app, "aw", @nobits
    .balign 8
zeroed:
    .zero 8
```

**新增 `source/user/disk_app.ld`**

```ld
OUTPUT_ARCH(riscv)
ENTRY(_disk_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x20000000;
    .text : { *(.text.app) *(.rodata.app) } :text

    . = 0x20004000;
    .data : { *(.data.app) } :data
    .bss (NOLOAD) : { *(.bss.app) } :data
    /DISCARD/ : { *(.riscv.attributes) }

    ASSERT(SIZEOF(.text) <= 4096, "disk app code exceeds a page")
    ASSERT(ADDR(.bss) + SIZEOF(.bss) <= 0x20005000, "disk app data exceeds a page")
}
```

给 `source/kernel/main.c` 加入 `#include "shell.h"`。从 `virtio_blk_init();` 之后、原先的 `#if CORTEX_FS_DEMO` 之前插入：

```c
#if CORTEX_SHELL_DEMO
    smp_start();
    shell_run();
#else
```

在后面的 `user_run();` 之后、函数关闭大括号前插入 `#endif`。这样两条启动路径都复用 virtio-blk 和 SMP 初始化。

在 `source/Makefile` 添加 `SHELL_DEMO ?= 0`。给 `main.o` 和 `trap.o` 添上 `kernel/shell.h` 依赖，只给 `main.o` 的编译配方添上 `-DCORTEX_SHELL_DEMO=$(SHELL_DEMO)`。在内核 `OBJECTS` 末尾追加 `$(BUILD)/shell.o $(BUILD)/elf_load.o`，然后加入：

```makefile
.PHONY: shell-app
shell-app: $(BUILD)/shell-app.elf

$(BUILD)/disk_app.o: user/disk_app.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -c $< -o $@

$(BUILD)/shell-app.elf: $(BUILD)/disk_app.o user/disk_app.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/disk_app.ld $< -o $@

$(BUILD)/shell.o: kernel/shell.c kernel/shell.h kernel/elf_load.h kernel/panic.h \
                   kernel/trap.h abi/syscall.h drivers/uart.h fs/fs.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/elf_load.o: kernel/elf_load.c kernel/elf_load.h fs/fs.h \
                      mm/page.h mm/vm.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
```

把新规则放在既有构建规则后面，保留 `all` 为默认目标。`shell-app.elf` 只作为文件写入磁盘镜像，内核链接规则不依赖它。可以在不重编内核的情况下替换磁盘应用。

### 15.6　准备镜像并验收

**新增 `tests/ch15_shell.py`**

```python
"""Build a dedicated CortexFS image or run the Shell regression in QEMU."""

import argparse
import os
from pathlib import Path
import select
import subprocess
import tempfile
import time

from ch12_fs import DIRENT, FS_END, FS_FIRST, IMAGE_SIZE, INODE, OWNER, SECTOR, SUPER, offset


def image_bytes(app):
    payload = app.read_bytes()
    if not 0 < len(payload) <= 32 * 1024:
        raise ValueError("shell-app.elf must fit in one CortexFS file")

    image = bytearray(IMAGE_SIZE)
    SUPER.pack_into(image, offset(0), b"CORTEXFS", 1, SECTOR,
                    FS_END - FS_FIRST, 1, 2, 3, 16, 64)
    records = (
        (b"readme.txt", 0o644, b"file from CortexFS\n"),
        (b"hello.elf", 0o644, payload),
        (b"bad.elf", 0o644, b"not an ELF\n"),
        (b"private.txt", 0o600, b"owner-only text\n"),
    )
    for slot, (name, mode, data) in enumerate(records):
        block = 3 + slot * 64
        INODE.pack_into(image, offset(1) + slot * INODE.size,
                        len(data), OWNER, block, mode)
        DIRENT.pack_into(image, offset(2) + slot * DIRENT.size, slot + 1, name)
        image[offset(block):offset(block) + len(data)] = data
    return image


def read_until(proc, marker):
    result = bytearray()
    deadline = time.monotonic() + 10
    while marker not in result and time.monotonic() < deadline:
        ready, _, _ = select.select([proc.stdout], [], [], 0.1)
        if ready:
            chunk = os.read(proc.stdout.fileno(), 4096)
            if not chunk:
                break
            result.extend(chunk)
    text = result.decode(errors="replace").replace("\r\n", "\n")
    print(text, end="", flush=True)
    if marker not in result:
        raise RuntimeError(f"serial output did not contain {marker!r}")
    return text


def verify(qemu, kernel, image, expected):
    command = [
        qemu, "-machine", "virt", "-cpu", "rv64,sstc=true", "-bios", "none",
        "-kernel", str(kernel), "-m", "128M", "-smp", "3",
        "-display", "none", "-monitor", "none", "-serial", "stdio",
        "-global", "virtio-mmio.force-legacy=false",
        "-drive", f"if=none,id=disk,format=raw,cache=writethrough,file={image}",
        "-device", "virtio-blk-device,drive=disk",
    ]
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as proc:
        try:
            if "[shell] CortexFS ready" not in read_until(proc, b"cortex> "):
                raise RuntimeError("Shell mode did not start")
            steps = (
                (b"help", ("cat NAME | run NAME",)),
                (b"ls", ("\nreadme.txt\nhello.elf\nbad.elf\nprivate.txt\n",)),
                (b"cat readme.txt", ("\nfile from CortexFS\n",)),
                (b"cat private.txt", ("\npermission denied\n",)),
                (b"run private.txt", ("\npermission denied\n",)),
                (b"run bad.elf", ("\ninvalid ELF\n",)),
                (b"run missing.elf", ("\nfile not found\n",)),
                (b"run hello.elf", ("[shell] loaded from disk: hello.elf",
                                    "[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"run hello.elf", ("[disk-app] data and bss OK", "[shell] exit=0x07")),
                (b"quit", ("[shell] stopped",)),
            )
            for request, markers in steps:
                for byte in request + b"\r":
                    proc.stdin.write(bytes([byte]))
                    proc.stdin.flush()
                    time.sleep(0.003)
                end = b"[shell] stopped" if request == b"quit" else b"cortex> "
                reply = read_until(proc, end)
                if not all(marker in reply for marker in markers):
                    raise RuntimeError(f"unexpected response to {request!r}")
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()
    if image.read_bytes() != expected:
        raise RuntimeError("read-only Shell commands changed the image")
    print("\n[host] ch15 Shell and disk ELF regression passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--image", type=Path, help="create an interactive image without overwriting")
    mode.add_argument("--kernel", type=Path, help="run the regression on a temporary image")
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    payload = image_bytes(args.app)
    if args.image:
        with args.image.open("xb") as image:
            image.write(payload)
    else:
        with tempfile.TemporaryDirectory(prefix="cortex-ch15-") as folder:
            image = Path(folder) / "disk.img"
            image.write_bytes(payload)
            verify(args.qemu, args.kernel.resolve(), image, payload)


if __name__ == "__main__":
    main()
```

<a id="verify-ch15"></a>

用独立构建目录先生成应用，再创建专用镜像。`--image` 会拒绝覆盖已经存在的文件。已有同名镜像时，复用它或改用另一个镜像名。

```bash
make -C source BUILD=../build/ch15 shell-app
python3 -B tests/ch15_shell.py build/ch15/shell-app.elf --image build/ch15/disk.img
make -C source BUILD=../build/ch15 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 all
riscv64-linux-gnu-readelf -h -lW build/ch15/shell-app.elf \
  > evidence/ch15/app-elf.log
```

手动运行时，把同样的 Make 参数用在 `qemu` 目标。见到 `cortex> ` 后，可以逐条输入下列命令。程序退出后应出现新的提示符。`quit` 结束 Shell，之后按 **Ctrl+A**、**X** 退出 QEMU。

```bash
make -C source BUILD=../build/ch15 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu
```

```text
ls
cat readme.txt
cat private.txt
run bad.elf
run hello.elf
run hello.elf
quit
```

运行自动化回归并保存串口记录。先开启 Bash 的 `pipefail`，Python 测试失败时整条管道也会返回失败。

```bash
set -o pipefail
python3 -B tests/ch15_shell.py build/ch15/shell-app.elf \
  --kernel build/ch15/kernel.elf 2>&1 | tee evidence/ch15/shell-regression.log
```

| 验收项       | 通过标准                                                                                       |
| ------------ | ---------------------------------------------------------------------------------------------- |
| 串口交互     | 命令回显、提示符、目录枚举和文本读取均正常                                                     |
| 文件约束     | 私有文件读取和加载均拒绝，缺失文件及无效 ELF 有错误反馈                                        |
| 磁盘加载     | `readelf` 显示 RX 和 RW 两个 LOAD 段。连续两次运行都打印数据与 BSS 校验通过，并返回 `0x07` |
| 退出与持久性 | 两次应用退出都回到 Shell，`quit` 可结束交互，宿主确认整张磁盘镜像字节未改动                  |

本章示例已在 QEMU 10.2.1 验证。应用从 CortexFS 连续加载两次，均通过已初始化数据和 BSS 检查并返回 `0x07`。拒绝了私有文件、无效 ELF 和缺失文件。磁盘镜像前后逐字节相同，第十四章的原有文件调用回归也通过。

### 15.7　只替换应用，不重新链接内核

在实验副本中，先保存内核 ELF 的哈希。编辑 `source/user/disk_app.S`，在原消息串追加 `[disk-app] built in chapter 15\n`，保留 `data and bss OK`。仅重建 `shell-app`，再核对哈希，用一张**新镜像**装入更新后的应用。

```bash
sha256sum build/ch15/kernel.elf > build/ch15/kernel-before.sha256
# 编辑 source/user/disk_app.S 后再运行下面的命令。
make -C source BUILD=../build/ch15 shell-app &&
  sha256sum -c build/ch15/kernel-before.sha256 &&
  python3 -B tests/ch15_shell.py build/ch15/shell-app.elf --image "$PWD/build/ch15/changed.img" &&
  make -C source BUILD=../build/ch15 DISK="$PWD/build/ch15/changed.img" \
    SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu
```

在 `cortex>` 再执行 `run hello.elf`，要求出现新消息、校验成功并退出 `0x07`。若仍看到旧消息，检查 `DISK` 是否指向新镜像；若出现 `invalid ELF`，先查段地址、长度和标志。`readelf -lW` 中 RW 段的 `MemSiz` 大于 `FileSiz`，差额包含不占用文件内容的 `.bss`。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

<a id="lab-ch16"></a>

## 第 16 章　八项能力的综合演示

> **动手入口：** [本章源码](learn/16-integration/) · [手动验收](#verify-ch16) · 自动验收 `python3 scripts/learn.py verify 16`。先想一想：手上的证据究竟能证明什么？

本章从第十五章合入后的工程重新构建，复跑磁盘、文件系统、换页、文件 ABI 和 Shell 五组回归，再用 GDB 核对三核计数与用户态抢占。早期章节的记录用来解释实现演进，本轮通过与否以新生成的日志为准。

### 16.1　准备演示与证据

| 能力 | 本轮验收判据 | 本轮记录 | 历史或补充证据 |
| --- | --- | --- | --- |
| 进程与线程 | 两个用户线程退出并回收共享地址空间；Shell 在两个独立运行中从磁盘加载 U 态程序并返回提示符 | `fs.log`、`shell.log` | [第 7 章 GDB](evidence/ch07/gdb-switch.log)证明两个进程用不同 `satp` 访问相同的栈 VA；[第 8 章 GDB](evidence/ch08/gdb-threads.log)证明线程共享 `satp`。本轮不重跑这两种早期构建 |
| 处理机调度 | 时钟中断进入 `user_preempt`，传入的恢复 PC 与 `sepc` 相同 | 手工 `gdb.log` | [第 9 章的单核与三核对照](evidence/ch09/) |
| 同步与互斥 | 原子计数和锁保护计数均为 6,000，B 阻塞后接手 A 的锁并读取 42 | `fs.log`、手工 `gdb.log` | [第 10 章记录了锁持有者与等待状态](evidence/ch10/gdb-sync.log) |
| 虚拟内存与页面置换 | 匿名页换出后重新读回，页数据与磁盘记录吻合，退出时页框和交换槽归还 | `paging.log` | [第 13 章 Svade 对照](evidence/ch13/paging-regression.log)，默认综合脚本不运行 |
| 文件系统 | 读写经过真实 virtio-blk，重启后目录、inode 与文件内容保持一致 | `disk.log`、`fs.log` | — |
| 系统调用 | U 态通过文件调用写入并回读 32 字节，宿主核对实际文件内容 | `file-abi.log` | — |
| 权限与安全 | 窗口越界读、匿名页取指、访客访问私有文件和非法用户缓冲区均被拒绝 | `paging.log`、`file-abi.log`、`shell.log` | — |
| Linux 工具链与调试 | 独立构建 RV64 内核、核对用户 ELF 的 LOAD 段，用 GDB 观察三核和陷阱现场 | `manifest.log`、`app-elf.log`、手工 `gdb.log` | — |

演示先展示启动、同步与抢占，再展示换页和文件权限，最后从 Shell 启动磁盘应用。几组用例的编译开关不同，每种配置使用独立的内核和磁盘。**`summary.log` 的通过只表示五组宿主回归通过**，不代表 GDB、现场 Shell 或可选 Svade 对照已采集；这些结果要看各自日志。

### 16.2　串联五组 QEMU 宿主回归

参考 [本章 `tests/ch16_demo.sh`](learn/16-integration/tests/ch16_demo.sh)：从新建日志目录建立隔离构建，每个场景独立产生镜像，失败时停止并保留失败日志。清单记录路径、工具和开关；如果源码在 Git 中跟踪，也记录版本与改动。独立源码包同样能执行回归。

<a id="verify-ch16"></a>

**动手练习：** 选三项主张（例如所有 hart 进入 S 态、页内容经换出仍一致、访客不能读私有文件），逐一标出哪份日志的哪一行，或哪个宿主不变量，支持它。汇总漏掉的用例不能算通过，应顺着失败用例找构建和串口日志。

从工程根目录运行。`mktemp` 为本轮分配新目录，脚本最后打印 `evidence: 绝对路径`，保留这个路径供 GDB、现场演示和归档使用。不要使用书中已归档的 `evidence/ch16/run01`：其中的 `workdir` 是原机器的构建路径。

```bash
mkdir -p evidence/ch16 &&
  run_root=$(mktemp -d "$PWD/evidence/ch16/run-XXXXXX") &&
  run_dir="$run_root/logs" &&
  bash tests/ch16_demo.sh "$run_dir"
```

各回归脚本在自己的临时镜像中运行。磁盘和文件系统场景会重启同一临时镜像，分页场景另外检查越界和 NX，文件 ABI 场景同时检查分页与固定页两种构建。Shell 场景连续两次运行 `hello.elf`，并覆盖权限拒绝和 ELF 格式错误。

`manifest.log` 记录源码目录、构建开关、工具版本和产物哈希；有 Git 跟踪记录时也保存版本及工作区状态。`workdir` 只用于寻找**本轮、当前机器**的 ELF。若要发布可复核的验收，先提交源码和脚本，再在干净的检出中重跑。

若本机支持 Svade，可以额外复跑分页用例并留一份单独的日志；这不是五组回归通过的必要条件：

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
set -o pipefail
python3 -B tests/ch13_paging.py "$work/paging/kernel.elf" \
  "$work/guard/kernel.elf" "$work/nx/kernel.elf" --svade \
  2>&1 | tee "$run_dir/paging-svade.log"
```

### 16.3　为本轮镜像补录 GDB

两个终端都进入工程根目录，不要切换提交或修改源码。**终端一**继续使用上一步的 `run_dir`；若换了终端，先把 `run_dir` 设为脚本刚打印的证据路径。启动本轮文件系统构建。它具有第十章的同步演示，也保留定时器抢占。

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
test -f "$work/fs/kernel.elf" &&
  make -C source BUILD="$work/fs" CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 \
    GDB_PORT=12316 qemu-gdb
```

**终端二**输入相同的证据路径，加载同一个内核 ELF。`-cd` 让 GDB 把相对日志路径写在本轮目录内：

```bash
read -r -p '粘贴本轮 evidence: 后的绝对路径: ' run_dir
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
test -f "$work/fs/kernel.elf" &&
  gdb-multiarch -q -cd="$run_dir" "$work/fs/kernel.elf"
```

如果找不到 ELF，先核对是否误用了历史 `manifest.log`；若本轮 `build/` 已清理，回到第 16.2 节重新生成本轮构建和日志。然后在 GDB 输入：

```gdb
set logging file gdb.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12316
info threads
hbreak *user_run
continue
p atomic_counter
p protected_counter
disable 1
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
detach
set logging enabled off
quit
```

GDB 应枚举三个 CPU，两个计数器均为 6,000。进入 `user_preempt` 时，`scause` 应为 `0x8000000000000005`，`sepc` 与 `a1` 应相同。脱离 GDB 后等线程退出并回收地址空间，再在终端一按 **Ctrl+A**、**X** 退出 QEMU。

### 16.4　现场演示一次磁盘启动路径

继续在工程根目录使用同一个 `run_dir`。为现场演示单独创建镜像，并把串口会话保存在本轮日志目录。脚本的 `shell.log` 不替代这份交互记录。

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
set -o pipefail
test -f "$work/shell/shell-app.elf" &&
  image_dir=$(mktemp -d "$work/shell/interactive-XXXXXX") &&
  python3 -B tests/ch15_shell.py "$work/shell/shell-app.elf" \
    --image "$image_dir/disk.img" &&
  make -C source BUILD="$work/shell" DISK="$image_dir/disk.img" \
    CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu \
    2>&1 | tee "$run_dir/shell-interactive.log"
```

```text
ls
cat readme.txt
run hello.elf
run hello.elf
cat private.txt
run bad.elf
quit
```

查看目录后，先后展示两次磁盘 ELF 从 U 态以 `0x07` 退出，并回到同一个 Shell。再展示私有文件拒绝与坏 ELF 拒绝。最后看到 `[shell] stopped`，按 **Ctrl+A**、**X** 退出。第 16.2 节的 `shell.log` 保存了同类场景的逐条文本记录。

本章脚本已在 QEMU 10.2.1 上实跑。八种构建配置和五组宿主回归均通过。GDB 看到三个 CPU，两组计数均为 6,000，并捕获到 `scause=0x8000000000000005` 的用户态抢占，传入 PC 与 `sepc` 一致。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。
综合验收请保留本轮 `summary.log`，分别核对 GDB 与交互日志；没有跑 Svade 时标明未复测。

<a id="lab-ch17"></a>

## 第 17 章　自动化回归与性能基准

> **动手入口：** [本章源码](learn/17-benchmark/) · [手动验收](#verify-ch17) · 自动验收 `python3 scripts/learn.py verify 17`。先想一想：换出少了，就一定更快吗？

第十六章把八项能力的验收串成了可重复运行的脚本。本章先用同一脚本做正确性门槛，再固定匿名页访问负载，只改变 Clock 分页器允许驻留的页数。记录每轮真实换入、换出与峰值驻留页数，并测量完整 QEMU 运行的宿主用时。

### 17.1　运行正确性门槛

```bash
mkdir -p benchmarks evidence/ch17
```

顺做路线可以在改动前运行一次基线检查。它只用于区分前一章已有问题和本章引入的问题，结果留在 `build/`，不作为第 17 章正式证据。跳章路线直接到第 17.4 节。

```bash
mkdir -p build &&
  before_dir=$(mktemp -d "$PWD/build/ch17-before-XXXXXX") &&
  bash tests/ch16_demo.sh "$before_dir/regression"
```

正式测量前，必须用新目录重跑五组回归，尤其是磁盘镜像逐字节检查和第十三章的越界、不可执行页负例。若还要复查 GDB 或可选的 Svade 对照，按第十六章单独执行，不算在五组宿主回归内。基准程序也会逐轮调用分页验证器，任何数据错误都会终止本次测量。

### 17.2　让驻留预算可以独立编译

在 `source/mm/vm.h` 中用下面的条件定义替换原来的 `VM_ANON_RESIDENT_LIMIT` 定义：

```c
#ifndef VM_ANON_RESIDENT_LIMIT
#define VM_ANON_RESIDENT_LIMIT 3u
#endif
```

在 `source/Makefile` 的顶部配置区加入 `ANON_LIMIT ?= 3`。在 **`vm.o` 和 `user.o`** 两条编译配方中都加上 `-DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT)`，放在 `-c` 前。前者执行驻留限制，后者打印预算并检查结果，两者必须使用同一个值。原有的静态断言仍约束预算小于六页。

| 项目 | 两组共同设置                                                                           |
| ---- | -------------------------------------------------------------------------------------- |
| 负载 | 第十三章的六个匿名页，每次从相同字节的 CortexFS 镜像启动                               |
| 运行 | 同一台宿主、同一个 QEMU 和工具链、三 hart、128 MiB、`PAGING_DEMO=1`、`FILE_DEMO=0` |
| 变量 | A 组 `ANON_LIMIT=3`，B 组 `ANON_LIMIT=5`                                           |
| 采样 | 每组启动预热一次，再各测十次。奇偶轮交换先后顺序，每次使用新进程与重置后的镜像         |

为两组使用独立构建目录。Make 根据文件时间决定是否重编，复用同一目录并改变参数可能混进旧目标文件。第 17.4 节在提交实现后为每轮新建目录，再按以上设置构建。

### 17.3　复用第十三章的验证器

逐字符输出的用户日志可能因抢占交织。为给回归一个稳定的通过标记，在 `source/kernel/user.c` 的 `finish` 函数开头加入下面的代码。线程 A 只有在分页读回检查成功后才会以状态零退出。内核在退出系统调用中一次输出整行。

```c
#if CORTEX_PAGING_DEMO
    if (current->id == 0 && status == 0) {
        uart_puts("[paging] user data verified\n");
    }
#endif
```

在 `tests/ch13_paging.py` 把原先的用户数据通过标记换成 `[paging] user data verified`，再导入 `time`。把 `verify_paging` 的关键字参数改为 `*, svade=False, budget=3`。在写好本轮镜像后，替换原先调用 `boot` 的一行：

参照 [本章 `benchmarks/ch17_paging.py`](learn/17-benchmark/benchmarks/ch17_paging.py)：它在每轮重建夹具、让两种预算各预热一次，并交替运行顺序。清单记录两个 ELF 的真实哈希和工具版本；时间摘要排除预热，原始 CSV 保留每条记录。`--runs 1` 适合冒烟检查，不能作为典型耗时。

<a id="verify-ch17"></a>

**动手练习：** 按测量行逐项算计数平衡，再比较排除预热后的耗时范围。若范围重叠就如实写出；不能只以中位数宣称加速。预算不对或标记缺失先查旧对象和测试所在的章目录。图样、镜像检查不通过时先修正确性，不解释时间。

在仓库根目录运行下列命令。`run_dir` 每次都不同；宿主回归、两个构建和基准使用同一份章节代码；读取和复跑不需要 Git 历史。若回归失败，不进入基准。命令最后打印证据路径，后续归档使用这个路径。

```bash
mkdir -p evidence/ch17 build &&
  run_dir=$(mktemp -d "$PWD/evidence/ch17/run-XXXXXX") && (
    set -euo pipefail
    bash tests/ch16_demo.sh "$run_dir/regression"

    work=$(mktemp -d "$PWD/build/ch17-XXXXXX")
    for budget in 3 5; do
        make -C source BUILD="$work/limit$budget" CPUS=3 FS_DEMO=1 FILE_DEMO=0 \
          PAGING_DEMO=1 SHELL_DEMO=0 PAGING_FAULT_TEST=0 ANON_LIMIT="$budget" all \
          2>&1 | tee "$run_dir/build-limit$budget.log"
    done
    python3 -B benchmarks/ch17_paging.py "$work/limit3/kernel.elf" \
      "$work/limit5/kernel.elf" --out "$run_dir/bench" --runs 10
    printf 'evidence: %s\n' "$run_dir"
  )
```

`regression/manifest.log` 和 `bench/manifest.log` 应指向同一源码目录；做正式发布取证时在干净检出上运行并保留版本号。`bench/samples.csv` 保留两次预热和二十次正式样本，统计只读 `phase=sample`。如果中途失败，先看对应的构建日志或 `bench/qemu.log` 最后的组别和轮次；缺少 `regression/summary.log` 或 `bench/summary.log` 的目录不能作为完整结果。重跑整个代码块会自动分配新目录，不写入已归档的 `regression01` 或 `bench01`。

### 17.5　解读并归档

[干净检出复跑](evidence/ch17/run02-clean/) 在 WSL 2 / QEMU 10.2.1 上使用 `d0c5df1`，先通过五组宿主回归，再完成每组十次正式测量。先查两个清单的提交和产物哈希，再查样本中的 `peak` 分别为 3 和 5，以及每轮的用户数据和镜像检查。该轮 [summary.log](evidence/ch17/run02-clean/bench/summary.log) 的结果如下：

| 驻留预算 | 换入／换出（每次运行） | 宿主全程用时中位数 | 最小–最大 |
| --- | --- | --- | --- |
| 3 页 | 6／9 | 354.884 ms | 349.832–357.859 ms |
| 5 页 | 6／7 | 354.894 ms | 353.475–357.565 ms |

**对这一个负载，增加两页驻留预算让每轮少两次换出，换入仍是六次；没有测出端到端提速。** 宿主用时包括 QEMU 启动、串口和 I/O，两个中位数仅差约 0.01 ms，范围有重叠。十次样本用最近秩计算的 P95 等于当组最大值，不能据此推断长期尾延迟。

早期 [regression01](evidence/ch17/regression01/) 与 [bench01](evidence/ch17/bench01/) 保留为历史开发记录。它们的清单记录的是第 16 章提交加未提交的第 17 章改动；历史结果同样是换出 9→7、换入不变，两组中位数为 362.280 与 362.201 ms，不作为本轮干净检出的结果。

本轮验证通过后，保留 `$run_dir` 下的两个清单、构建与 QEMU 日志、原始样本和两个总结。发布候选若有新的源码改动，重新取证。

# 第六篇　发布与架构取舍

<a id="lab-ch18"></a>

## 第 18 章　用 Gitflow 发布与修复版本

**本章是发布演练，不是发布公告。** 练习使用新建的纯本地仓库，不改 Cortex-Σ 的分支、标签或远端。实际发布仅在团队批准且验收完成时进行。原始项目已有 `v1.0.0`，不要移动该标签。

<a id="verify-ch18"></a>

### 先在离线仓库验收

> **动手入口：** [演练脚本](scripts/release-practice.sh) · [检查标签与回合](#verify-ch18) · 自动验收 `python3 scripts/learn.py verify 18`。

从参考仓库运行下面的练习并检查结果。它建立新的仓库，不继承工作区的钩子、签名、远端或凭据。

```bash
out=$(mktemp -d)
bash scripts/release-practice.sh "$out"
practice=("$out"/release-practice-*)
practice=${practice[0]}
git -C "$practice" cat-file -t refs/tags/practice-v1.0.0
git -C "$practice" rev-list --parents -n 1 'practice-v1.0.0^{commit}'
git -C "$practice" rev-list --parents -n 1 'practice-v1.0.1^{commit}'
git -C "$practice" ls-tree --name-only 'practice-v1.0.0^{commit}'
git -C "$practice" ls-tree --name-only develop
```

应有 `[learn] release and hotfix rehearsal passed`、两个标签对象，两个被标记的合并提交均有两个父提交。`main` 位于第二个标签，两个修复都进入 `develop`；`next.txt` 只在 `develop`，未随首发进入。`git -C "$practice" remote -v` 应为空。

**练习：** 先不看脚本最后的断言，自己用 `rev-parse` 与 `merge-base --is-ancestor` 找两个合并点的父提交，证明热修从首发而非晚于首发的开发版本切出。标记只有一个父提交或错带下周期内容时，查 `--no-ff`、起点分支和打标签的时机。正式发布还需通过[项目发布门槛](docs/launch-checklist.md)，并在干净候选上重新验证。

以下 18.1–18.3 是实际项目的 [Gitflow](https://nvie.com/posts/a-successful-git-branching-model/) 流程参考，**不是课程验收所需命令**。没有对外发布计划时，到离线验收通过即可停。

### 18.1　创建发布分支

用干净检出的回归清单确认已验收提交的 SHA。若 `develop` 已前进，不要从未经验证的新 HEAD 切发版分支。以下命令确认所选 commit 在 `develop` 历史上，再从这个 commit 切出分支：

```bash
git switch develop &&
  git pull --ff-only origin develop &&
  read -r -p '粘贴已验收提交的 SHA: ' tested_commit &&
  git merge-base --is-ancestor "$tested_commit" HEAD &&
  git switch -c release/1.0.0 "$tested_commit" &&
  git push -u origin release/1.0.0
```

若在 `release/1.0.0` 提交了发布修正，必须在新提交上重跑最终版回归与适用的基准，记录该候选版本的源码 SHA、开关、产物哈希和结果；不要沿用切分支前的通过记录。

### 18.2　合入 main、打标签并回合 develop

1. 从 `release/1.0.0` 向 `main` 开 PR。审阅通过后用 **Create a merge commit** 合并，先保留发布分支。
2. 从已合并的 PR 页面复制合并提交 SHA，运行下方命令，在这次发布的合并提交上创建并推送附注标签。
3. 如果发布分支在切出后有新增提交，从同一个 `release/1.0.0` 向 `develop` 开 PR，用 **Create a merge commit** 带回发布修正。如果发布分支的提交已经包含在 `develop`，可直接确认回合完成。若回合有冲突，从最新 `develop` 创建临时同步分支，在该分支合入发布分支并解决冲突，再开 PR 回合 `develop`。
4. 确认版本标签已推送且发布修正已回合，再删除发布分支。GitHub 发布说明和产物关联到已推送的 `v1.0.0` 标签。

```bash
git fetch origin
read -r -p '粘贴 release PR 的合并提交 SHA: ' release_commit
git merge-base --is-ancestor "$release_commit" origin/main &&
  git tag -a v1.0.0 "$release_commit" -m "Release v1.0.0" &&
  git push origin refs/tags/v1.0.0
```

### 18.3　紧急修复已发布版本

```bash
git switch main
git pull --ff-only origin main
git switch -c hotfix/1.0.1
```

完成修复和回归后推送分支，用 **Create a merge commit** 合入 `main`，在该 PR 的合并提交上打 `v1.0.1` 标签。将同一修复回合 `develop`。如果已有正在准备的 `release/*` 分支，则将修复回合该发布分支，由该版本的发布回合带入 `develop`。确认修复已进入所需分支后，再删除临时分支。

| 验收项         | 检查方法                                                                                                                |
| -------------- | ----------------------------------------------------------------------------------------------------------------------- |
| 版本可定位     | `git show --no-patch v1.0.0` 可查看标签及对应的发布合并提交                                                           |
| 修正已回合     | 确认发布分支提交已包含在 `develop`，有回合 PR 时核对其合并记录。紧急修复如先回合发布分支，核对对应的 `release/*` PR |
| 临时分支已清理 | 标签推送且回合完成后，在 GitHub 分支列表检查                                                                            |

<a id="lab-ch19"></a>

## 第 19 章　宏内核、微内核与 Unikernel 的设计对照

> **动手入口：** [复用第 15 章源码](learn/15-disk-elf/) · [验收与设计对照](#verify-ch19) · 自动验收 `python3 scripts/learn.py verify 19`（仅验证宏内核路径）。

第十五章在 Cortex-Σ 的串口终端输入 `run hello.elf`，内核从磁盘读取 ELF、建立用户页表、进入 U 态，应用退出后重新显示提示符。沿着这条已跑通的路径，可以看到架构选择的实际含义：驱动在哪里执行，文件权限由谁检查，程序故障能影响哪些组件。

### 19.1　定位 Cortex-Σ 的内核边界

Cortex-Σ 采用小型宏内核结构。陷阱处理、调度、物理页分配、Sv39、CortexFS 与 virtio-blk 均属于同一个 S 态内核。它们分散在不同源码目录，通过函数调用协作。M 态承担早期启动、配置 PMP 和设置陷阱委托等职责，日常系统服务由 S 态提供。宏内核可以做模块化组织。Linux 的可加载模块同样说明，分开构建与在独立保护域执行是两种不同的设计决定。 [Linux Kernel Internals](https://www.kernel.org/doc/mirror/lki.pdf)

以当前 Shell 模式为例：

1. **命令入口**。S 态 Shell 从 UART 收到命令，以访客 UID 调用 ELF 加载器。
2. **文件与设备**。`elf_load` 经 CortexFS 检查读取权限和文件边界，CortexFS 通过 virtio-blk 读取磁盘镜像。文件系统与块驱动之间是内核函数调用。
3. **装入与执行**。加载器检查 ELF 的入口与段权限，建立独立的 U 态代码、数据和栈映射，再通过 `sret` 启动。应用输出时通过 `ecall` 回到内核。
4. **返回终端**。应用退出后，陷阱返回路径恢复 Shell 的调用现场。Shell 切回内核根页表、回收应用页和私有页表，然后再次显示提示符。

| 路径 | 仓库入口 |
| --- | --- |
| 终端与 ELF | `source/kernel/shell.c`、`source/kernel/elf_load.c` |
| 文件与块设备 | `source/fs/fs.c`、`source/drivers/virtio_blk.c` |
| 页表与特权级切换 | `source/mm/vm.c`、`source/kernel/trap.c`、`source/kernel/trap_entry.S` |
| 可重放记录 | `evidence/ch15/shell-regression.log`、`evidence/ch16/run01/shell-interactive.log` |

### 19.2　如果把同一条路径放进微内核

以 seL4 的设计为参照，特权核心负责线程、地址空间、IPC 和能力等基本机制。文件服务、设备驱动和程序加载服务可以作为用户态组件运行，各自获得完成任务所需的访问权限。具体由谁创建进程、解析 ELF 或重启服务，取决于微内核之上的系统设计。 [seL4 内核文档](https://docs.sel4.systems/projects/sel4/) · [seL4 IPC 教程](https://docs.sel4.systems/Tutorials/ipc)

如果将 Cortex-Σ 的磁盘加载路径按这个思路拆分，Shell 先请求加载服务，加载服务向文件服务读取 ELF，文件服务再请求块设备服务。跨组件传递的是文件标识、偏移、长度、完成状态，以及经授权的数据缓冲区。小消息可以用 IPC，大块数据可以经受控的共享页传递。实际代价取决于消息、调度和数据传递方式。

把块驱动移出内核可以缩小驱动错误直接触及的 CPU 地址空间。要把这点变成可验证的隔离，还需要限制设备映射与 DMA，并设计服务退出后请求如何失败、丢失状态如何恢复。服务可以单独重启，也要考虑缓存、未完成写入与磁盘一致性。仅把 `virtio_blk.c` 移到用户目录不会改变这些边界。

### 19.3　如果把同一用途做成 Unikernel

以 MirageOS 为例，构建时将应用和它需要的网络、存储、并发等库组合成专用镜像，在虚拟化环境部署。常见做法是在实例内部使用一个地址空间，实例与实例之间依靠虚拟机边界，再配合语言或运行时提供的保护。 [MirageOS 技术背景](https://mirageos.org/docs/technical-background) · [Unikernels 原始论文](https://anil.recoil.org/papers/2013-asplos-mirage/)

如果需求变成「一台实例启动后只完成 `hello.elf` 的工作」，可以在构建时把该程序与必要的控制台和存储库一起链接，启动即执行。这样可以省去通用 Shell 和运行时装载路径。若需求仍是「现场选择磁盘里的任意应用并隔离运行」，则仍要设计相应的装载、资源回收和保护机制。两种目标的部署与更新单位不同。

<a id="verify-ch19"></a>

### 19.4　对照取舍与证据

按[手动实验](#manual-replay)准备 `15-disk-elf` 副本后运行下面的命令。找到私有文件的 `permission denied`、程序 `data and bss OK`、退出 `0x07` 和返回提示符。沿 `run_file`、`elf_load`、文件系统与块驱动跟踪执行路径。

```bash
make -C source BUILD=../build/ch19 CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 all shell-app &&
  python3 -B tests/ch15_shell.py build/ch19/shell-app.elf --kernel build/ch19/kernel.elf
```

**设计练习：** 为三种架构分别填写 `run hello.elf` 与 `run private.txt` 的执行域、权限判断者、IPC 或函数调用、缓冲区和 DMA 归属、失败通知和可重启单位。设想块驱动不再报告完成；说明超时由谁判断、未完成请求能否安全重试。只把 Cortex-Σ 的宏内核路径写成实测；另两种仍是推演。

| 维度 | Cortex-Σ 的宏内核 | seL4 式微内核系统 | MirageOS 式 Unikernel |
| --- | --- | --- | --- |
| 主要组织单位 | 共享特权内核中的模块 | 拥有明确权限的用户态服务 | 针对应用构建的专用镜像 |
| 磁盘请求路径 | 内核文件系统直接调用块驱动 | 文件服务与块设备服务通过 IPC 等机制协作 | 应用通过镜像内的存储库访问设备 |
| 主要隔离边界 | 用户与内核、不同用户地址空间 | 不同服务地址空间和能力授权 | 实例间的虚拟机边界，实例内依运行时设计 |
| 组件故障 | S 态驱动出错可能影响整个内核 | 服务故障可能局限于自身，恢复需处理状态和请求 | 镜像中的关键组件故障可能需要重启实例 |
| 更新方式 | 发布统一内核，用户程序可独立替换 | 服务可独立更新，协议和状态需要兼容 | 常见做法是重新构建、替换整个专用镜像 |

本书选择宏内核，是为了在一个可启动的工程中贯通陷阱、线程调度、虚拟内存与磁盘系统，并可以沿串口、GDB 和原始磁盘字节逐段验收。这个选择也让文件系统和块设备共享同一个特权故障域。如果后续要验证服务级隔离，可以先定义块设备服务的请求、缓冲区授权和失败返回，再改变该服务的执行位置，并复用第十一至十五章的正确性用例。

第十七章只对比了同一 Cortex-Σ 内核在三页与五页驻留预算下的表现。这些数据可以说明本实现内换页次数的变化。要比较三种架构的延迟、镜像体积或故障恢复，需先实现等价负载，固定硬件或虚拟机配置、初始镜像、样本数和测量边界。本章尚无这三种实现在相同条件下的测量数据。

<a id="appendices"></a>

# 附录 A–E

## A　构建与启动速查

以下命令在 Ubuntu 的仓库根目录执行。每种编译配置使用独立的 `BUILD`。`BUILD=../build/名称` 是相对于 `source/` 的路径，所以产物可从仓库根目录的 `build/名称/` 找到。重跑旧版本时，先确认当前提交已有相应的 Make 参数。

| 场景 | 构建参数 |
| --- | --- |
| 默认内核、文件调用与分页演示 | `CPUS=3`，其他参数取默认值 |
| 第十一章纯磁盘检查 | `CPUS=3 FS_DEMO=0 FILE_DEMO=0 PAGING_DEMO=0` |
| 第十二章文件系统持久化 | `CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0` |
| 第十三章匿名分页 | `CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1` |
| 第十三章越界读、NX 负例 | 在匿名分页参数基础上分别加 `PAGING_FAULT_TEST=1`、`PAGING_FAULT_TEST=2` |
| 第十四章固定页文件调用对照 | `CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=0` |
| 第十五章终端与 ELF | `CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0`，按 15.6 节先准备镜像 |
| 第十七章驻留预算对照 | 匿名分页配置下分别加 `ANON_LIMIT=3`、`ANON_LIMIT=5` |

~~~bash
make -C source BUILD=../build/check all
make -C source BUILD=../build/check qemu
~~~

`all` 构建内核并在镜像不存在时创建空白 raw 文件。已有镜像会被复用，适合重启持久性检查。验证首次启动时，另指定新的 `DISK` 路径。QEMU 的终端复用模式可用 **Ctrl+A**、**X** 退出。

## B　用户态 ABI 与错误返回

调用号放在 `a7`，参数依次放入 `a0–a2`。返回型调用通过 `a0` 返回结果。文件调用发生错误时，按 RV64 有符号整数解读 `a0`。示例中的 Shell 模式对独立磁盘程序仅开放 `putchar` 和 `exit`。

| 编号 | 调用 | 参数 | 返回或行为 |
| --- | --- | --- | --- |
| 1 | `putchar` | `a0` 的低 8 位 | 输出一个字节，成功返回 0 |
| 2 | `exit` | `a0` 的低 8 位 | 结束当前线程或磁盘程序，无返回 |
| 3 | `yield` | 无 | 主动让出，恢复后返回 0 |
| 4 | `mutex_lock` | 无 | 取得演示锁后返回 0，重复持有返回 `-35` |
| 5 | `mutex_unlock` | 无 | 成功返回 0，非持有者返回 `-1` |
| 6 | `open` | 文件名地址、打开模式 | 文件描述符或负错误码 |
| 7 | `read` | 描述符、用户缓冲区、字节数 | 实际读入量，EOF 为 0 |
| 8 | `write` | 描述符、用户缓冲区、字节数 | 成功返回字节数。写入替换整份文件内容 |
| 9 | `close` | 描述符 | 成功返回 0 |
| 其他 | 未知调用 | — | `-38`（`ENOSYS`） |

模式 `ABI_O_READ=1`、`ABI_O_WRITE=2`，描述符从 3 起，每张文件表最多四项。文件名最长 27 字节，单次 ABI 读写上限 4,096 字节。常见错误有 `-2 ENOENT`、`-5 EIO`、`-9 EBADF`、`-13 EACCES`、`-14 EFAULT`、`-22 EINVAL`、`-24 EMFILE`、`-36 ENAMETOOLONG`。具体分支见 `source/kernel/file_syscall.c`，编号以 `source/abi/syscall.h` 为准。

## C　地址和磁盘布局

以下地址范围采用左闭右开。每页 4 KiB，用户地址表列的是虚拟地址，设备寄存器与 RAM 列的是物理地址。

| 对象 | 起点或范围 |
| --- | --- |
| 内核所管理的 RAM | `[0x80000000, 0x84000000)`，分配器从链接符号 `__kernel_end` 起使用 |
| UART0 | `0x10000000` |
| virtio-mmio | 从 `0x10001000` 开始，步长 `0x1000`，共 8 个槽 |
| 用户代码页 | `0x20000000` |
| 用户栈 A、B | `0x20002000`、`0x20006000`，两者下方各有一页保护区 |
| 用户共享页 | `0x20004000`，Shell 模式在该地址装载 ELF 的读写段 |
| 匿名分页窗口 | `[0x20010000, 0x20016000)`，共 6 页 |

raw 镜像最少 8 MiB，每扇区 512 字节。区间以 `source/abi/disk_layout.h` 为准。

| 区域 | 扇区区间 | 用途 |
| --- | --- | --- |
| 测试扇区 | `[0, 1)` | 第十一章读写及重启回读 |
| CortexFS | `[1, 12288)` | 超级块、inode、根目录及文件内容 |
| 交换区 | `[12288, 16384)` | 512 个 4 KiB 交换槽，每槽八个扇区 |

CortexFS 文档里的块号相对于文件系统区域。例如文件系统块 0 对应 raw 镜像的扇区 1。分析交换槽时，槽 `i` 对应物理扇区 `12288 + 8 × i`。

## D　GDB 与常见故障

启动 QEMU 和运行 GDB 的终端必须使用相同的构建目录和编译开关。

~~~bash
make -C source BUILD=../build/check GDB_PORT=12340 qemu-gdb
~~~

在另一个终端：

~~~bash
gdb-multiarch -q build/check/kernel.elf
~~~

~~~gdb
target remote 127.0.0.1:12340
info threads
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
p/x $stval
~~~

| 观察结果 | 排查入口 |
| --- | --- |
| 文件看似存在，Make 仍提示 `No rule to make target` | 用 `ls -lb` 检查文件名，再用 `LC_ALL=C sed -n 'l' source/Makefile` 检查依赖行。零宽字符可能出现在路径或变量展开前 |
| 连接后停在 `0x1000` | 从 QEMU 复位 ROM 开始是正常现象。设置 `hbreak *_start` 后继续 |
| `scause=0x8` 或 `0x9` | 分别是 U 态和 S 态 `ecall`。按章节检查参数及 `sepc` |
| `scause=0x8000000000000005` | S 态时钟中断。调度器应接收原始 `sepc` |
| `scause=0xc`、`0xd`、`0xf` | 分别是取指、读和写缺页。用 `stval` 查是故障测试、保护页还是可换入的匿名页 |
| ELF 加载提示无效 | 用 `riscv64-linux-gnu-readelf -h -lW` 核对位宽、入口、程序头、RX/RW 装载段和文件大小 |

要留证时，在连远程之前设置 `set logging file 路径` 和 `set logging enabled on`。最后保留实际停点与寄存器读数。结束调试时用 `detach` 让目标继续，再按当前章节的完成标记退出 QEMU。

<a id="appendix-e"></a>

## E　验收证据与发布检查

| 想证明什么 | 查哪份记录 |
| --- | --- |
| 工具链和初始化目录 | `evidence/ch01/env_version.log`、`evidence/ch01/repo_tree.log` |
| 自研引导和特权级切换 | `evidence/ch02/qemu-boot.log`、`evidence/ch04/gdb-traps.log` |
| 用户态、地址空间与线程切换 | `evidence/ch06/gdb-user-abi.log`、`evidence/ch07/gdb-switch.log`、`evidence/ch08/gdb-threads.log` |
| 三核、时钟抢占与锁交接 | `evidence/ch09/gdb-preempt.log`、`evidence/ch10/gdb-sync.log` |
| 磁盘、文件、换页和 Shell | `evidence/ch11/` 至 `evidence/ch15/` 中的原始日志 |
| 综合回归、GDB 与现场 Shell | [第 16 章历史证据](evidence/ch16/run01/)：五组 `summary.log`、独立 GDB 记录与 `shell-interactive.log` 各自核对 |
| 同一干净提交的回归和性能数据 | [第 17 章干净复跑](evidence/ch17/run02-clean/)：两份清单、八种回归构建、两组样本和原始串口日志；`regression01`、`bench01` 为历史开发记录 |

### 发布检查

先记录候选源码 SHA、干净工作区、编译开关、工具版本及产物哈希。对实际发布候选复跑五组宿主回归；声称复查了 GDB、Svade 或交互 Shell 时，另附实际日志。性能结果保留全部原始样本并标明预热轮次。`build/` 内容可用源码和命令重建；需要随版本交付的镜像或二进制另作为发布产物保存。对外分发前还要核对[第三方来源与许可](docs/third-party-notices.md)及项目自己的授权。

按第十八章使用 `release/* → main` 的合并提交打版本标签，确认发布修正也已进入 `develop`。日志只证明本轮实际观测到的工程状态，不代替 GitHub Release、课程提交或教师验收的凭据。

### 课程交付检查

| 类别 | 提交前核对 |
| --- | --- |
| 团队与过程 | 实际课程团队为 **3–5 人**，指定队长。最终检查前至少有 8 次有实质内容的阶段提交；准备《选题与需求分析》《方案与环境准备》《开发日志》，确认最终包里实际存在，不用示例替代。 |
| 工程与复现 | README、完整源码、构建与运行入口、测试、必要资源和明确的版本信息。范例用[复现指南的 WSL 2 / Ubuntu 26.04.1 原生流程](docs/reproducibility.md)替代容器，免 KVM，用 QEMU 软件模拟和本地 GDB；仓库不声称提供已验证的 Dockerfile。完整工具版本以[环境日志](evidence/ch01/env_version.log)为准。 |
| 成果与测试 | 综合内核方向须完整构建和启动，至少覆盖 4 类核心机制并完成 1 项增强。附该方向成果报告、自动测试、原始日志和基准分析；历史实验与当前候选验证分开标注。演示稿 8–12 页，演示视频不超过 8 分钟。 |
| 贡献与素材 | 附个人贡献说明、AI 使用记录（包括人工验证；未使用则如实注明）、[第三方来源与许可清单](docs/third-party-notices.md)；由实际团队补全附加使用的资料、授权与修改项。 |
| 提交与确认 | 按课程要求命名 `班级_方向_团队编号_项目简称.zip`，检查 `README`、`source/`、`scripts/`、`tests/`、`docs/`、`evidence/` 等目录，另保留课程提交和教师检查凭据。 |
