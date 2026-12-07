# 19 · 用同一负载比较三种内核边界

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`8fce588`](https://github.com/qlAD/cortex-sigma/tree/8fce5888fea38dd5e08eeb78cd8818010f916162)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-19-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 8fce5888fea38dd5e08eeb78cd8818010f916162 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

## 问题：块驱动不再响应时，谁能恢复？

用真实命令比较架构，而不是背几个名词。本课只实测 Cortex-Σ 的宏内核路径；微内核和 unikernel 是**设计推演**，不做速度或跨架构实测声明。先预测 `private.txt` 在哪里被拒绝，以及 `run hello.elf` 之后什么代码运行在 U 态。

## 从一个实际实现取得证据

```bash
make -C source BUILD="$run/arch" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 all shell-app
set -o pipefail
python3 -B tests/ch15_shell.py "$run/arch/shell-app.elf" --kernel "$run/arch/kernel.elf" \
  | tee "$run/arch.log"
```

找到 `cat private.txt`、`run private.txt` 后的 `permission denied`；找到 `loaded from disk: hello.elf`、`data and bss OK`、`exit=0x07` 与返回提示符。沿 `source/` 跟踪 `kernel/shell.c:run_file` → `kernel/elf_load.c:elf_load` → `fs/fs.c` → `drivers/virtio_blk.c`，再看执行用户代码和 `shell_user_trap` 返回。文件权限在转入 ELF 前核查。把 U/S 切换和 S 态内部的普通 C 调用分开标注。宿主测试证明支持的命令和字节，不证明驱动崩溃恢复能力。

## 完成同负载设计对照

为三种架构分别填写 `run hello.elf` 与 `run private.txt` 的路径：执行域、IPC 或函数调用、权限判断者、有效缓冲区与设备/DMA 归属、错误接收方、能重启或更新的单位。再推演驱动不报告完成：什么超时，谁得到错误，未完成请求在重试前如何处置？用下面的检查点自评：

- **宏内核（路径已观测）：** S 态 Shell、文件系统、驱动和加载器在同一特权域内普通调用；加载的应用在 U 态。设备队列与等待在内核内。给出串口和权限检查函数证据。驱动错误可能波及整个内核，正常报错并不能证明故障隔离。
- **微内核（方案推演）：** 区分内核的 IPC/能力角色和用户态存储驱动/服务。说明怎样携带访客权限、哪个服务接收请求并持有缓冲区、主管怎样重启失败驱动并处理未完成请求。服务隔离不会自动保证重试安全。
- **Unikernel（方案推演）：** 说明应用、文件系统和驱动哪些被链接为同一镜像，虚拟机管理器提供什么外部边界。如果去掉动态加载，工作负载已从现场选程序变成构建期固定程序；明确取舍和驱动失效时需要重新部署的单位。

**完成条件：** 把日志支持的结论和设计预测分开。如果答案把 Shell 说成 U 态，或认为应用直接调用块驱动，回到源码跟踪重画边界。到这里，你既走完了第一条启动指令到磁盘程序的路径，也能用证据解释设计取舍。

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch19>) · [上一课 18](../18-release/README.zh-CN.md) · [回到课程](../README.zh-CN.md)
