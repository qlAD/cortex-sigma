# 03 · 串口、断言与 GDB

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`d725475`](https://github.com/qlAD/cortex-sigma/tree/d72547575bd4d126d3381d7ba07b326f0fb3cc24)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-03-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d72547575bd4d126d3381d7ba07b326f0fb3cc24 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 02 课的结果（参考 `13eb921`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：怎样区分「安静」和「故障」？

启动标志只能证明进度到过某个点；轮询串口能记录过程；故意走一次断言失败，才能确认内核无法继续时仍有诊断。构建前预测异常镜像应该出现哪些消息、不能出现哪些消息。

## 实现步骤

1. 在 `source/drivers/uart.c` 把 QEMU `virt` 的 16550（基址 `0x10000000`）当作 `volatile` 字节 MMIO。`uart_putc` 等发送保持寄存器空标志（`LSR & 0x20`），再向偏移 0 写一个字节。`uart_init` 设置 8N1；换行转换成 CRLF，方便串口终端阅读。`uart_puts` 只负责逐字符发送。
2. 在 `source/kernel/panic.h` 和 `.c` 定义 `KASSERT`：表达式只求值一次，失败时打印表达式字面值、源文件和行号。不依赖 libc，自己打印十进制行号，再停放当前执行流；不能回到断言已经证明条件不成立的路径。
3. `s_main` 先初始化 UART，再运行自检。编译正常版和 `PANIC_TEST=1` 强制断言版。这个开关会改变编译结果，复用构建目录可能用到上一轮对象文件。

```bash
make -C source BUILD="$run/normal" PANIC_TEST=0 qemu
make -C source BUILD="$run/panic" PANIC_TEST=1 qemu
```

每次 `qemu` 都用 **Ctrl+A、x** 退出。正常版有 `reached S-mode`、`assertions passed; entering idle`，没有 `[panic]`；异常版有 `ch03 forced panic` 而没有正常结束标志。不固定断言所在的具体行号。

## 调试一次真实启动

另一个终端执行 `make -C source BUILD="$run/normal" qemu-gdb`（使用同一个绝对 `$run`）。用匹配的 ELF 启动 GDB：

```bash
gdb-multiarch -q "$run/normal/kernel.elf"
```

```gdb
target remote 127.0.0.1:1234
hbreak s_main
continue
x/i $pc
detach
quit
```

断在 `s_main` 时，还未执行串口初始化。**练习：** 对比断在 `s_main` 和等待一行串口消息；串口驱动本身卡住时，哪种能定位进度？脱离后退出 QEMU。连不上时先查 QEMU 是否按调试模式启动、本机回环端口 1234 是否空闲，不要用旧 ELF 的符号。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 03 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch03>) · [上一课 02](../02-boot/README.zh-CN.md) · [下一课 04](../04-traps/README.zh-CN.md)
