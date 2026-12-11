<a id="lab-ch19"></a>

## 第 19 章　宏内核、微内核与 Unikernel 的设计对照

> **动手入口：** [复用第 15 章源码](../../../course/lessons/15-disk-elf) · [验收与设计对照](#verify-ch19) · 自动验收 `python3 -m tools.course verify 19`（仅验证宏内核路径）。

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
| 终端与 ELF | `source/kernel/shell.c`、`source/kernel/elf_loader.c` |
| 文件与块设备 | `source/fs/cortexfs.c`、`source/drivers/virtio_blk.c` |
| 页表与特权级切换 | `source/mm/address_space.c`、`source/kernel/trap.c`、`source/arch/riscv64/trap_entry.S` |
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

按[手动实验](../README.md#manual-replay)准备 `15-disk-elf` 副本后运行下面的命令。找到私有文件的 `permission denied`、程序 `data and bss OK`、退出 `0x07` 和返回提示符。沿 `run_file`、`elf_load`、文件系统与块驱动跟踪执行路径。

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

