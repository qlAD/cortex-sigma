# Learn OS by Building One · 从零实现操作系统

[English](README.md) · [项目首页](../README.zh-CN.md) · [工具链与调试](../docs/reproducibility.md)

从复位后的第一条指令做到 `cortex> run hello.elf`。来宾不用 Linux 内核，不用现成固件库隐藏 M→S 切换，也不需要 RISC-V 真机。每课都有待实现或调查的机制、动手实验、可观测的通过条件和排错方法。

## 开始之前

使用 Linux 或 WSL 2 的 Ubuntu 26.04。[第 01 课](01-setup/README.zh-CN.md)安装 RV64 GCC/Binutils、QEMU、GDB、Git、Make、Python。建议能读短小的 C 函数和基本汇编。学习时注意三组区别：宿主命令与来宾命令、物理地址与虚拟地址、陷阱入口的实时寄存器与保存现场的值。`readelf` 说明的是**文件**，QEMU 和 GDB 展示的是**正在跑的来宾**。

<a id="build-track"></a>

## 顺做：从空仓库开始

1. 按[第 01 课](01-setup/README.zh-CN.md)分开建立参考克隆与自己的学习仓库。不要在 Windows 文件系统或含空格、逗号的路径构建。
2. 按顺序完成 02–17，每课先实现，再在**你自己的源码树**里运行验证，保留约定的标记语义。例如 `python3 "$ref/scripts/learn.py" verify 06 --tree "$PWD"` 检查学习仓库，而不是答案。如果想改调度、输出或布局，先保留一份对齐基线。最后完成第 18–19 课的发布演练与设计练习。
3. 在学习仓库本地提交进度。会改变参考行为的选做修改放在独立分支或工作树。无需把参考仓库的 Git 历史合到自己的仓库，也不需要推送。

<a id="reference-patches"></a>

### 核对参考实现或补齐进度

每个源码阶段都有两个固定提交导出的参考补丁，只涉及 `source/`、`tests/` 和 `benchmarks/`，没有报告、验收归档或 Git 设置。先读、动手实现，再检查参考差异；**只有起点兼容时才应用**。以下从自己的学习仓库完成第 05 课后开始；`$ref` 为参考克隆的绝对路径：

```bash
patch_file=$(mktemp)
python3 "$ref/scripts/learn.py" patch 06 >"$patch_file" &&
  git apply --stat "$patch_file" &&
  git apply --check "$patch_file" &&
  git apply "$patch_file"
```

若只想查看差异，生成补丁后即可停下。检查失败先保留已有成果：对照涉及的文件，或在另一个工作树检出第 06 课结束快照。不要重置或强制覆盖自己的代码。其他课用对应编号；01 是空仓库起步，18–19 不引入源码补丁。

<a id="replay-track"></a>

## 跳课：独立复跑任意一节

使用完整克隆（浅克隆先运行 `git fetch --unshallow`）。从参考仓库根目录执行当课的工作树命令，不要从其他旧章检出入口。每课用本课结束快照的 Makefile 和测试。旧快照形成时还没有这套讲义，请在参考克隆或 GitHub 保持文档打开。不要拿新版本镜像复跑旧课，也不要用同一 `BUILD` 混编不同开关。

```bash
python3 scripts/learn.py list
python3 scripts/learn.py verify 13
python3 scripts/learn.py chain
python3 scripts/learn.py verify --all
```

不带 `--tree` 的 `verify` 会建隔离参考工作树，运行验收并打印 `build/` 下的日志位置。`chain` 从第 01 课骨架开始，在全新仓库比对整条补丁链。两者都不改当前源码树，也不能替代 GDB、真实终端与架构作业。退出方式和工具版本见[复现指南](../docs/reproducibility.md)。

## 全部 19 课

| 阶段 | 课程 | 完成信号 |
| --- | --- | --- |
| 启动 | [01 · 工具链与空仓库](01-setup/README.zh-CN.md) | RISC-V 编译目标与干净的骨架仓库 |
| 启动 | [02 · 没有固件的启动](02-boot/README.zh-CN.md) | 读到 S 态内核写下的标志 |
| 启动 | [03 · 串口与 GDB](03-uart/README.zh-CN.md) | 正常串口、独立的预期断言、调试断点 |
| 特权与内存 | [04 · 陷阱与时钟](04-traps/README.zh-CN.md) | S 态 `ecall` 返回、三次时钟中断 |
| 特权与内存 | [05 · 物理页与 Sv39](05-sv39/README.zh-CN.md) | 别名读写一致、零地址拒绝 |
| 特权与内存 | [06 · 第一个用户程序](06-user-mode/README.zh-CN.md) | U 态 `ecall`、未知调用返回 −38、退出 0 |
| 调度 | [07 · 进程](07-processes/README.zh-CN.md) | 不同根页表下的同一虚拟栈地址 |
| 调度 | [08 · 线程](08-threads/README.zh-CN.md) | 同根不同栈，末次退出才释放 |
| 调度 | [09 · 抢占与多 hart](09-preemption/README.zh-CN.md) | 单 hart 上时钟也能切换任务 |
| 调度 | [10 · 原子操作与锁](10-locks/README.zh-CN.md) | 双计数正确，B 醒来已持锁 |
| 磁盘 | [11 · Virtio 块设备](11-virtio/README.zh-CN.md) | 扇区字节重启后还在，写入不越界 |
| 磁盘 | [12 · CortexFS](12-filesystem/README.zh-CN.md) | 同盘重启正常挂载，权限与边界正确 |
| 磁盘 | [13 · 按需分页和真实换页](13-swap/README.zh-CN.md) | 六页写回读对，最多三页驻留 |
| 磁盘 | [14 · 用户文件 ABI](14-file-abi/README.zh-CN.md) | 合法缓冲区完整往返，错误权限与指针被拒 |
| 磁盘 | [15 · Shell 与磁盘 ELF](15-disk-elf/README.zh-CN.md) | 替换磁盘程序而内核哈希不变 |
| 证据 | [16 · 综合验收](16-integration/README.zh-CN.md) | 五组宿主检查以及独立的交互与调试观察 |
| 证据 | [17 · 驻留预算基准](17-benchmark/README.zh-CN.md) | 正确性门槛、原始样本和计数对照 |
| 发布与设计 | [18 · 离线发布与热修](18-release/README.zh-CN.md) | 本地标签位于正确合并点、修复已回合 |
| 发布与设计 | [19 · 三种内核设计](19-architecture/README.zh-CN.md) | 用同一负载分清实证和架构推演 |

[橙皮书](<../Cortex-Σ 从零到一橙皮书.md#chapter-index>)保留更详细的实现和原始证据。以上每课都能独立完成，橙皮书用于进一步阅读。
