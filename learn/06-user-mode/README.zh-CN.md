# 06 · 第一个 U 态程序

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`ea5891c`](https://github.com/qlAD/cortex-sigma/tree/ea5891ce73e76d3fc9e50c7415db77cba07d1799)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-06-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" ea5891ce73e76d3fc9e50c7415db77cba07d1799 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 05 课的结果（参考 `b4b6292`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：用户程序不能碰 UART，怎么打印？

先做一个能看清完整往返的 ABI。`a7` 是调用号，`a0` 是第一个参数或返回值。`PUTCHAR=1`、`EXIT=2`，未知编号返回 `-38`（`ENOSYS`）。用户态不能直接访问监督态 UART，要由内核代做。

## 实现步骤

1. 用 `source/user/hello.S`、`user.ld` 构建入口虚拟地址为 `0x20000000` 的小型用户 ELF。Makefile 提取可装入的内容为 `user.bin`，由 `source/kernel/user_image.S` 嵌进内核。**本课不是磁盘装载。**
2. `source/kernel/user.c` 把镜像复制到用户态 R/X 页，分配独立的用户 R/W 栈并保留内核映射。复制指令字节后同步指令取指。设置初始 PC 和栈；`user_enter` 准备 `sepc`、清 `sstatus.SPP` 并用 `sret` 进入 U 态。
3. 委托 U 态 `ecall`（原因码 8）。在 `trap_entry.S` 用 `sscratch` 交换栈并保存用户寄存器，再按 `a7` 分发。未知或会返回的调用把结果写回现场里的 `a0`，`sepc` 加 4。退出在本课进入内核的终止路径，还没有用户调度器。
4. 用户程序先调用未知编号 `0x7f` 检查 `-38`，再逐字节 `PUTCHAR`，最终退出 `0`。内核和应用共用 `source/abi/syscall.h` 的编号。

```bash
make -C source BUILD="$run/user" all
riscv64-linux-gnu-readelf -h -lW "$run/user/user.elf"
make -C source BUILD="$run/user" qemu
```

应得到 RISC-V ELF，入口 `0x20000000`；串口依次显示 `entering U-mode`、`ABI v0 self-test passed`、`exit status=0x00`。再按 **Ctrl+A、x**。**练习：** 在汇编的消息中追加 `\n[user] my first program`，保留原通过行及换行。用新目录重建，验证退出前两行都出现。

## 验证第一次陷阱来自 U 态

用同一构建运行 `qemu-gdb`，另开 `gdb-multiarch -q "$run/user/kernel.elf"`。分发器入口应读到 `scause=8`、`SPP=0`、`a7=0x7f`；返回后的用户指令处应读到 `a0=0xffffffffffffffda`（RV64 的有符号 −38）。内核 ELF 不必包含用户符号，可用 `objdump` 查看 `user.elf`。用户立刻缺页时，先查 U/R/X、U/R/W 和报告的错误地址，不要先改 ABI。

```gdb
target remote 127.0.0.1:1234
hbreak *s_trap_dispatch if $scause == 8
continue
p/x $scause
p/x ($sstatus & 0x100)
p/x $a7
set $return_pc = $sepc + 4
hbreak *$return_pc
continue
p/x $a0
detach
quit
```

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 06 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch06>) · [上一课 05](../05-sv39/README.zh-CN.md) · [下一课 07](../07-processes/README.zh-CN.md)
