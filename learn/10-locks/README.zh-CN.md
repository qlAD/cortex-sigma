# 10 · 原子操作、自旋锁与阻塞互斥

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`4141a7e`](https://github.com/qlAD/cortex-sigma/tree/4141a7ea65fbcbb96af98f9f1e2fec6f725d048e)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-10-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 4141a7ea65fbcbb96af98f9f1e2fec6f725d048e && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 09 课的结果（参考 `7a157aa`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：自旋和阻塞都在等，谁能继续工作？

先用很短的共享计数展示跨 hart 同步，再做 A 持锁时 B 必须让出可运行资格的互斥。预测三 hart 各加 2,000 次的计数，以及 A 解锁后的所有权交接顺序。

## 实现步骤

1. 在 `source/kernel/sync.c` 用每 hart 的 `ready`/`done` 标志同步，发布是 release store，观察是 acquire load。一个计数用 `__atomic_fetch_add(..., __ATOMIC_RELAXED)`，只要求算术更新不可分割；另一个普通 `++counter` 由自旋锁保护：acquire exchange 取锁、release store 放锁。等完所有 `done` 后校验，而非等一个拍脑袋的时间。
2. `source/kernel/user.c` 的用户互斥在引导 hart 的调度器中维护 owner 和 waiter。B 竞争失败时保存返回现场和 PC，标记阻塞并挑其他可运行线程。忙等会浪费时间片，也可能挡住有用进度。
3. 解锁先把所有权给 B，再令 B 可运行。B 从 lock 系统调用返回时已经持锁。在用户演示中 A 先写入 `42`，再移交；B 醒来后要读到 `42`。这是只支持一个等待者的教学互斥，不是通用 SMP 用户同步库。

```bash
make -C source BUILD="$run/locks" CPUS=3 qemu
```

检查 `atomic and spinlock counters match`、`acquired A → blocked B → handoff A -> B`、`B woke with ownership and read 42`，以及两次零退出与回收，再退出 QEMU。**练习：** 如果只唤醒 B、owner 却仍为空，lock 返回的契约还成立吗？B 没进展时查状态和保存的 PC；计数不一致时查原子更新、锁内存序和 done 汇合。

对同一构建运行 `qemu-gdb`，用 `gdb-multiarch -q "$run/locks/kernel.elf"` 连接。在内核自检之后的 `user_run` 处两个计数都应为 `6000`。

```gdb
target remote 127.0.0.1:1234
hbreak *user_run
continue
p atomic_counter
p protected_counter
detach
quit
```

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 10 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch10>) · [上一课 09](../09-preemption/README.zh-CN.md) · [下一课 11](../11-virtio/README.zh-CN.md)
