# 07 · 进程与隔离地址空间

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`3798361`](https://github.com/qlAD/cortex-sigma/tree/3798361e35ba18c84c39865c6739a74f2805ec32)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-07-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 3798361e35ba18c84c39865c6739a74f2805ec32 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 06 课的结果（参考 `ea5891c`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：A 和 B 写着同一个虚拟栈地址，就真在用同一页吗？

进程把保存的执行现场与一个地址空间绑定起来。两个根页表可把同样的虚拟栈地址翻译到不同物理页。先预测两个进程都调用 `YIELD` 时，`satp`、保存的 `user_sp` 和用户指令布局哪些相同。

## 实现两个进程的调度

1. 在 `source/mm/vm.c` 增加私有根页表的创建和销毁，复用监督态映射但只释放该进程拥有的页和表。每个进程在**相同**虚拟地址映射用户代码和独立栈页。不能把共享内核页表当成进程私有资源。
2. `source/kernel/user.c` 的 `process` 保存根页表、ID、PC 和 `trap_frame`。`setup` 给 A、B 装同一程序，但传不同初始参数。在 `source/abi/syscall.h` 增加 `YIELD=3`。
3. 在 `YIELD` 保存当前现场和**下一条指令 PC**。`resume` 选一个可运行进程，更新 `satp` 并 `sfence.vma`，把选中进程的保存现场写回内核栈上的返回现场，再回 U 态。退出时先记录状态，再设为不可调度；切走当前根页表之后才能释放它。
4. `source/user/hello.S` 让两个进程各打印两次、中间主动让出。本课是协作调度，还不是时钟抢占。仅看到交替消息不能证明地址隔离。

```bash
make -C source BUILD="$run/proc" qemu
```

应依次看到 `A1`、`B1`、`A2`、`B2`、两次 `0x00` 退出和 `both address spaces reclaimed`。按 **Ctrl+A、x** 退出。

## 直接比较地址空间

对同一构建运行 `qemu-gdb`，用 `gdb-multiarch -q "$run/proc/kernel.elf"` 连接。断在分发器最初入口，此时 `a0` 是保存现场的指针，查看两次的 `satp` 和 `user_sp`；不能把当前内核 `sp` 当作用户栈。

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8 && $a7 == 3
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
continue
p/x $satp
p/x ((struct trap_frame *)$a0)->user_sp
detach
quit
```

**练习：** 记录两对值并解释为什么虚拟栈地址相同并不破坏隔离。预期 `satp` 不同、保存的用户栈地址相同。某进程反复打印第一行时检查保存的让出 PC 是否前进；若 B 打印了 A 的标签，检查两份现场和初始参数。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 07 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch07>) · [上一课 06](../06-user-mode/README.zh-CN.md) · [下一课 08](../08-threads/README.zh-CN.md)
