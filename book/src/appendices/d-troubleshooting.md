<a id="appendix-d"></a>

## D　GDB 与常见故障

启动 QEMU 和运行 GDB 的终端必须使用相同的构建目录和编译开关。

~~~bash
make -C source BUILD=../build/check GDB_PORT=12340 qemu-gdb
~~~

在另一个终端：

~~~bash
gdb-multiarch -q build/check/kernel.elf
~~~

~~~gdb
target remote 127.0.0.1:12340
info threads
hbreak *s_trap_dispatch
continue
p/x $scause
p/x $sepc
p/x $stval
~~~

| 观察结果 | 排查入口 |
| --- | --- |
| 文件看似存在，Make 仍提示 `No rule to make target` | 用 `ls -lb` 检查文件名，再用 `LC_ALL=C sed -n 'l' source/Makefile` 检查依赖行。零宽字符可能出现在路径或变量展开前 |
| 连接后停在 `0x1000` | 从 QEMU 复位 ROM 开始是正常现象。设置 `hbreak *_start` 后继续 |
| `scause=0x8` 或 `0x9` | 分别是 U 态和 S 态 `ecall`。按章节检查参数及 `sepc` |
| `scause=0x8000000000000005` | S 态时钟中断。调度器应接收原始 `sepc` |
| `scause=0xc`、`0xd`、`0xf` | 分别是取指、读和写缺页。用 `stval` 查是故障测试、保护页还是可换入的匿名页 |
| ELF 加载提示无效 | 用 `riscv64-linux-gnu-readelf -h -lW` 核对位宽、入口、程序头、RX/RW 装载段和文件大小 |

要留证时，在连远程之前设置 `set logging file 路径` 和 `set logging enabled on`。最后保留实际停点与寄存器读数。结束调试时用 `detach` 让目标继续，再按当前章节的完成标记退出 QEMU。

