# 08 · 线程、共享页表与生命周期

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`1ccc007`](https://github.com/qlAD/cortex-sigma/tree/1ccc0078fa4786e2ce29364736d528cc61a1869c)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-08-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 1ccc0078fa4786e2ce29364736d528cc61a1869c && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 07 课的结果（参考 `3798361`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：共享根页表，但不共享现场，会发生什么？

第 07 课每个可调度现场有自己的根。本课的两个线程共享代码和数据页，但是寄存器现场独立，用户栈地址也互不重叠。先预测 A 退出而 B 仍运行时，A 能释放什么。

## 实现步骤

1. 在 `source/kernel/user.c` 拆分结构：`address_space` 保存根页表和引用数，`thread` 保存 PC、现场与栈 VA。`space_init` 建共享的代码、数据映射。在**同一**根页表映射两个不同的用户栈地址，不再把同一 VA 分别解释成不同页。
2. A、B 都加入，`refs=2`。在 `source/user/hello.S` 令 A 写共享状态后输出 A1 并让出，B 读到并推进到 B2 后让出；A 已经退出后，B 还能输出 B3 并完成。这里是固定演示，不是通用线程创建 API。
3. 退出释放调用者自己的栈映射（看 `vm_space_unmap_stack`），由 `space_put` 递减引用。只在最后一次退出时销毁共享地址空间。在 `vm_space_destroy` 释放旧页表前切回内核根；现场与 PC 的切换不应和内存归属混为一谈。

```bash
make -C source BUILD="$run/threads" qemu
```

预期 `refs=2`、`A1`、`B2`、A 退出且 `refs=1`、`B3`、B 退出且 `refs=0`，最后 `shared address space reclaimed`。两次状态均为 `0x00`。最后用 **Ctrl+A、x** 退出。

## 观察共享和最终销毁

同一构建运行 `qemu-gdb`，用 `gdb-multiarch -q "$run/threads/kernel.elf"` 连接。对比第 07 课：这次两次让出的 `satp` 相同，保存的栈 VA 不同。最终销毁时看到 `refs=0`，且已切出旧根。**练习：** 如果 A 释放的是整个根而非自己的栈，指出 B 最早在哪一步会失败。B 恢复时陷阱或最后引用数不为零，优先查资源生命周期，而不是打印字串。

```gdb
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
quit
```

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 08 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch08>) · [上一课 07](../07-processes/README.zh-CN.md) · [下一课 09](../09-preemption/README.zh-CN.md)
