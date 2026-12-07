# 02 · 没有固件的启动

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`13eb921`](https://github.com/qlAD/cortex-sigma/tree/13eb9213858c19277a1da1d1c199100d2587d532)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-02-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 13eb9213858c19277a1da1d1c199100d2587d532 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 01 课的结果（参考 `d926846`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：谁先于 `s_main` 运行？

指定 `-bios none` 后，QEMU 的复位跳板之后就交给自己的镜像。启动 hart（RISC-V 硬件线程）运行在 M 态，C 内核要运行在 S 态。先想想：没有串口驱动，如何证明它已经执行到了那里？

## 实现步骤

1. 在 `source/linker.ld` 指定 `ENTRY(_start)`，将 `.text.boot` 首先放到 RAM 地址 `0x80000000`，定义对齐的栈与 BSS，导出 `__stack_top`、`__bss_start`、`__bss_end`。`source/Makefile` 使用 freestanding RV64 工具链，不链接宿主的 CRT 和 libc；`0x80000000` 附近地址使用 `-mcmodel=medany`。
2. 在 `source/boot/entry.S` 屏蔽 M 态中断，将 `mtvec` 指向停放循环，让非 0 号 hart 停放。设置 `sp`，逐双字清零 BSS，最后进入 `m_start`。不能在栈准备好之前让 C 函数执行序言。
3. 在 `source/boot/mstart.S` 保持 `satp` 为直通，并用初始 TOR PMP 区域允许 S 态访问 RAM。清除 `mstatus.MPP` 后设为 S（`01`），写 `mepc=s_main` 并执行 `mret`。`mret` 同时取返回地址和目标特权级；普通跳转不会退出 M 态。
4. 在 `source/kernel/main.c` 向 `volatile boot_stage` 写入 `BOOT_STAGE_S_READY`（`0x53324f4b`），再进入 idle。先检查 ELF 入口 `0x80000000`，以及 `_start`、`s_main`、`boot_stage` 三个符号。

```bash
make -C source BUILD="$run/boot" all
riscv64-linux-gnu-readelf -h "$run/boot/kernel.elf"
riscv64-linux-gnu-nm "$run/boot/kernel.elf" | grep -E ' (_start|s_main|boot_stage)$'
make -C source BUILD="$run/boot" qemu
```

## 观察无串口的启动

按 **Ctrl+A，再按 c** 进入 QEMU 监视器。输入 `xp /1wx` 加上本轮 `nm` 打出的 `boot_stage` 地址（十六进制加 `0x` 前缀）。要看到的是一个 32 位字 `0x53324f4b`，不是屏幕排列的四个字节。用监视器的 `quit`，或 **Ctrl+A、x** 退出。这个终端是 QEMU 监视器，不是 Cortex-Σ 的 Shell。

**练习：** 改 `source/kernel/boot.h` 里的标志常量，用新的 `BUILD` 重跑并读内存。标志应跟着变化；运行参考检查前恢复原值或把练习留在独立分支。结果仍为零时检查本轮 ELF、物理地址、`mepc` 和 PMP。单是没有串口输出，在本课是正常的。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 02 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch02>) · [上一课 01](../01-setup/README.zh-CN.md) · [下一课 03](../03-uart/README.zh-CN.md)
