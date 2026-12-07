# 13 · 按需分页与真实磁盘换页

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`f9b9b26`](https://github.com/qlAD/cortex-sigma/tree/f9b9b26e830f950eed09e41ab2498cd7b80e73b3)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-13-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" f9b9b26e830f950eed09e41ab2498cd7b80e73b3 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 12 课的结果（参考 `56fa5fd`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：另三页到哪里去了？

用户访问六个匿名页，而驻留预算只有三。首次访问可能分配零页；访问换出的页必须从磁盘恢复原字节。先预测驻留峰值，并想想保护故障**不应该**对磁盘或页表做什么。

## 实现步骤

1. `source/abi/user_layout.h` 划出六页用户窗口；`source/user/paging.S` 写有区分度的页图样，第二轮全部读回。匿名窗口不与代码和栈重叠，程序初始化时不把匿名页全部映射。
2. `source/kernel/trap.c` 区分窗口内 U 态读写缺页、取指错误和窗口外地址。`source/mm/vm.c` 的 `vm_pager_fault` 在零页和磁盘槽读回之间选择；`slot + 1` 记为 backing，0 表示无后备。有效匿名页 U/R/W，不能取指。
3. 超出驻留预算前，在 `evict_anon` 用时钟指针：A 位置位就给第二次机会，清 A 并让旧翻译失效；没访问的候选先写盘，再清 PTE、释放物理页。换入成功后归还槽；本课一个已映射页不会同时占有旧交换槽。Svade 下对已驻留页的受限 A 位故障可不经 I/O 解决。
4. 地址空间退出时释放映射和剩余槽。用独立的 `PAGING_FAULT_TEST=1/2` 版本检查窗口外读和在不可执行页取指。运行**第 13 课快照自带**的宿主测试，当前主线后来更改了日志判据。

```bash
make -C source BUILD="$run/paging" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=0 all
make -C source BUILD="$run/guard" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=1 all
make -C source BUILD="$run/nx" CPUS=3 FS_DEMO=1 PAGING_DEMO=1 PAGING_FAULT_TEST=2 all
set -o pipefail
python3 -B tests/ch13_paging.py "$run/paging/kernel.elf" "$run/guard/kernel.elf" \
  "$run/nx/kernel.elf" | tee "$run/paging.log"
```

从 `paging.log` 看 `resident budget=3`、非零的 `in`/`out`、`peak=3`、两个线程都以 `status=0x00` 退出，以及物理页归还。宿主比对写过的槽里真实的 4 KiB 页图样，并验证文件区和 scratch 不变。两个负例分别是 `(scause, stval) = (13, 0x20016000)`、`(12, 0x20010000)`，镜像不变。不把归档里的换出具体次数当成固定判据。仅在 QEMU 提供所需的两个 CPU 属性时加 `--svade`。

上面的原版判定器还要求 `all anonymous words verified after paging` 完整连续，但这条提示逐字符输出，可能被抢占打断。如果固定快照只报缺少这条提示，用 `python3 "$ref/scripts/learn.py" verify 13` 在隔离工作树复跑。复跑以 A 线程的内核退出记录为准（读回校验通过后 A 才能以 `0x00` 退出），仍检查盘面、计数、资源回收和缺页负例。带 `--tree` 则原样运行你自己工作树中的判定器。

**练习：** 对照日志和 `evict_anon`，解释为什么负载完成、尚未清理时 `out - in = 3`，以及为什么这不能说明退出后泄漏了三个槽。第 17 课会用后续引入的基准接口改变预算。来宾读回成功但宿主发现盘面字节不对时，先检查 PPN 和扇区单位，而不是先更改负载。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 13 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch13>) · [上一课 12](../12-filesystem/README.zh-CN.md) · [下一课 14](../14-file-abi/README.zh-CN.md)
