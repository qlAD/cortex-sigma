# 09 · 多 hart 启动与时钟抢占

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`7a157aa`](https://github.com/qlAD/cortex-sigma/tree/7a157aa77d9a8c9fb66a4ab039491b371fbec46b)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-09-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 7a157aa77d9a8c9fb66a4ab039491b371fbec46b && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 08 课的结果（参考 `1ccc007`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：多任务一定需要多核吗？

时钟可以在**一个** hart 上抢占不主动让出的用户线程。更多 hart 是额外执行资源：本课让它们上线，但用户调度演示仍在引导 hart 上运行。先预测 `CPUS=1` 和 `CPUS=3` 两轮哪些现象会变。

## 实现步骤

1. 在 `source/boot/entry.S` 按 `mhartid` 给各 hart 单独的栈，并为主、从路径分别设置 M→S 的入口。`source/kernel/smp.c` 先发布内核根页表和就绪状态，再让从 hart 使用。发布用 release/acquire 配对，不能把 `volatile` 读当作内存序契约。
2. 从 hart 激活发布的 Sv39 根，报告进入 S 态的 hart ID，然后 idle；不能重做引导 hart 的全局初始化。
3. `trap.c` 通过 `SPP` 识别打断 U 态的定时中断，保存现场后传 `user_preempt(frame, pc)`，保留**当时被打断的 PC**，并安排下一时钟期限。同步 `ecall` 才在本路径的对照中需要 +4。
4. `user.c` 复用 `pick_next`/`resume` 完成抢占；用户程序做有界忙循环，不依赖主动 `YIELD` 才能切换。

```bash
make -C source BUILD="$run/one" CPUS=1 qemu
make -C source BUILD="$run/three" CPUS=3 qemu
```

每轮见 `shared address space reclaimed` 后按 **Ctrl+A、x**。第一轮只上线 `{0}`，第二轮上线 `{0,1,2}`；两轮都有 A1/B1/A2/B2 和两个零退出。退出行和上线消息可交错，不能把整份串口日志逐字比对。

## 查抢占原因，不只看串口

用对应的 Make 调用带 `CPUS=3 BUILD="$run/three" qemu-gdb`，另开 `gdb-multiarch -q "$run/three/kernel.elf"`。两次定时触发的 `user_preempt` 都应见 `0x8000000000000005`，`a1` 的 PC 等于 `sepc`。**练习：** 用单 hart 作为对照，解释这为何能支持分时，却不能证明性能加速或跨 hart 用户调度。

```gdb
target remote 127.0.0.1:1234
info threads
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
continue
p/x $scause
p/x $sepc
p/x $a1
detach
quit
```

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 09 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch09>) · [上一课 08](../08-threads/README.zh-CN.md) · [下一课 10](../10-locks/README.zh-CN.md)
