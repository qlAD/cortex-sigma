# 04 · 陷阱、返回地址与时钟

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`2fa5476`](https://github.com/qlAD/cortex-sigma/tree/2fa5476ec265247e28a42078f11eca7332db1d24)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-04-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 2fa5476ec265247e28a42078f11eca7332db1d24 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 03 课的结果（参考 `d725475`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：每次陷阱都要跨过一条指令吗？

`ecall` 是同步异常：若返回原 PC，就会再次执行它。时钟中断可能发生在指令之间，跳过保存的 PC 反而会漏执行。先预测哪条路径应该改 `sepc`。

## 实现步骤

1. 在 `source/boot/mstart.S` 把 S 态 `ecall` 和监督态时钟中断委托给 S 态，同时允许较低特权级读时间并启用 Sstc。QEMU 要支持 Sstc，它提供 S 态自己的比较寄存器。
2. 在 `source/kernel/trap.c` 将 `stvec` 指向 `s_trap_entry`；在 `source/kernel/trap_entry.S` 保存整数寄存器后才调用 C 分发器，再恢复同一个现场并用 `sret` 返回，而不是用普通 C 返回跳回被打断的 PC。
3. 读取 `scause` 分派。S 态 `ecall` 的原因码是 9，把保存的 PC 加 4，因为 `ecall` 是 32 位指令。监督态时钟中断在 RV64 上是 `1<<63 | 5`，保持 `sepc` 不变。读 `time`，把 `stimecmp` 设置为将来，再开 `sie.STIE` 和 `sstatus.SIE`。演示数到三次后关闭时钟中断。

```bash
make -C source BUILD="$run/traps" qemu
```

串口依次看到 `S-mode ecall returned`、`received 3 supervisor interrupts` 和正常 idle。用 **Ctrl+A、x** 退出。如果 QEMU 不接受 `sstc`，检查版本和 CPU 属性；如果 `ecall` 一直没返回，先查委托位和 `sepc` 的处理。

## 读取两种陷阱原因

对同一构建运行 `qemu-gdb`，另开 `gdb-multiarch -q "$run/traps/kernel.elf"`。在分发器入口处 CSR 仍反映本次陷阱，应先读到 9，再读到 `0x8000000000000005`。可以继续观察后续时钟。**练习：** 解释为什么中断路径不改返回 PC，以及 `ecall` 的加 4 为什么不能照搬到故障和压缩指令。

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
continue
p/x $scause
p/x $sepc
detach
quit
```

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 04 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch04>) · [上一课 03](../03-uart/README.zh-CN.md) · [下一课 05](../05-sv39/README.zh-CN.md)
