<a id="prep-ch04"></a>

## 0.4　嵌入式开发与调试

现在我们已经知道怎样做出程序文件。接着有个实际问题：你在自己的电脑上写代码，程序却要给一台 RISC-V 机器执行，手边也许没有那台机器。这一节只要分清三个工具各自做什么。

- **交叉 GCC**在 WSL 里运行，产出 RISC-V 机器指令。写和编译代码用的电脑，与最终执行这些指令的机器可以不同。
- **QEMU**在电脑上模拟一台 RISC-V 机器。它接收 ELF，然后按目标机器的规则运行里面的指令。
- **GDB**连到这台模拟机器，能喊停、单步，并查看寄存器里的值。下面我们用它确认加法的结果。

课件还区分了编译器的三个角色。**build** 是构建编译器的机器，**host** 是运行该编译器的机器，**target** 是生成的代码最终运行的机器。先记住本实验里，GCC 跑在 WSL，编出来的程序跑在 QEMU 模拟的 RV64 机器。

实验里有两个源文件。每次手敲两条编译命令再敲一条链接命令，很容易漏一步。我们把「生成哪个文件」「它依赖哪些文件」「需要时运行什么命令」写进一个 `Makefile`，再用 `make` 处理。比如 `add.c` 改了，Make 会重建 `add.o`，然后把它重新链接进 `prep.elf`。

读下面的 Makefile 时，先认冒号左边的目标和右边的依赖。下一行以 Tab 开头，是要执行的命令。`$@` 代表冒号左边的目标，`$<` 代表第一个依赖，`$^` 代表所有依赖并去重。`.PHONY` 声明 `all` 和 `clean` 这样的动作名称。

用一条构建链读下面的 Makefile。命令 `make` 先选中 `all`，从 `all` 找到 `prep.elf`，再向下找到 `start.o` 和 `add.o`。两个目标文件各自有源文件，Make 先把这两个分支准备好，再回到链接规则。

| 操作 | 会执行哪些构建动作 | 原因 |
| --- | --- | --- |
| 从空实验目录第一次构建 | 汇编 `start.o`、编译 `add.o)、链接 `prep.elf` | 目标文件和 ELF 都缺失 |
| 紧接着再运行 `make` | 无需编译或链接 | 文件及其依赖的时间戳已满足规则 |
| 只改 `add.c` | 重建 `add.o`，随后重新链接 | `start.o` 的前置依赖没有变化 |
| 运行 `make clean` | 执行删除三个构建产物的配方 | `clean` 是要求立即执行的伪目标 |

### 从目标文件到可调试的 RV64 ELF

下面要做的程序可以先用四句话读懂。入口先准备一小段供函数使用的内存，叫**栈**。接着把 **2** 和 **3** 放进两个寄存器。然后去执行 C 函数 `add_bias`，加上内存里的 **4**。函数跑完，入口留在 `done` 处，方便我们停住查看结果。

在上一节的实验目录创建这些文件。`0x80000000` 是本实验安排代码开始的位置，`0x` 表示后面的数用十六进制书写。栈顶地址按 16 字节对齐，这个约定会在 0.5 用函数调用说明。

```bash
cat > start.S <<'EOF'
    .section .text
    .globl _start
_start:
    la sp, __stack_top
    li a0, 2
    li a1, 3
    call add_bias
    .globl done
done:
    j done

    .section .data
    .balign 8
    .globl bias
bias:
    .dword 4

    .section .bss
    .balign 16
    .space 4096
    .globl __stack_top
__stack_top:
EOF
cat > Makefile <<'EOF'
CROSS := riscv64-linux-gnu-
ARCH := -march=rv64i -mabi=lp64

.PHONY: all clean
all: prep.elf

prep.elf: start.o add.o
	$(CROSS)ld --no-relax -Ttext=0x80000000 -e _start -o $@ $^

start.o: start.S
	$(CROSS)gcc $(ARCH) -g -c $< -o $@

add.o: add.c
	$(CROSS)gcc $(ARCH) -mcmodel=medany -ffreestanding -fno-pic -O2 -g -c $< -o $@

clean:
	rm -f start.o add.o prep.elf
EOF
make
riscv64-linux-gnu-readelf -h -l prep.elf
```

这里用 `-mcmodel=medany` 生成 PC 相对的静态数据寻址，允许访问链接在 `0x80000000` 附近的 `bias`。再次运行 `make`，目标应已是最新状态。修改 `add.c` 后，Make 只需重新编译对应目标文件并链接。

QEMU 的系统模拟模式提供 CPU、内存和设备模型，适合调试内核启动；用户模式适合运行另一种 ISA 的用户程序。GDB 可调试本地进程，也可连接远端目标。GCC 的 `-g` 保留调试信息，给 GDB 的 ELF 应与 QEMU 加载的版本一致。实验在第一个终端启动 QEMU，`-S` 暂停 CPU，`-gdb tcp:127.0.0.1:1234` 指定 GDB 连接地址。课件的快捷选项 `-s` 使用默认 TCP 1234 端口。

```bash
qemu-system-riscv64 -machine virt -m 128M -nographic -bios none \
  -kernel prep.elf -gdb tcp:127.0.0.1:1234 -S
```

在第二个 WSL 终端进入同一实验目录并运行 `gdb-multiarch prep.elf`。依次连接、设断点、检查执行结果。裸机没有标准输出，结果保存在 `a0` 中。

```text
(gdb) target remote 127.0.0.1:1234
(gdb) break _start
(gdb) break done
(gdb) continue
(gdb) x/5i $pc
(gdb) si
(gdb) info registers pc sp
(gdb) continue
(gdb) p/d $a0
$1 = 9
```

`si` 单步一条机器指令，`x/5i $pc` 反汇编当前位置及后续指令。退出 GDB 后，在 QEMU 窗口按 `Ctrl-a` 再按 `x` 退出模拟器。这套流程会在[第 3 章](../lessons/03-uart.md#lab-ch03)用于定位真实内核的启动和断言。

如果跟着实验跑，可以用几处现象判断自己走到哪一步。

| 观察结果 | 可以怎样解释 |
| --- | --- |
| GDB 刚连接时停在 `0x1000` 附近 | 处理器已暂停在 QEMU 的复位入口，继续后会到达 ELF 中的 `_start` |
| `break _start` 报出 `0x80000000` | GDB 从带符号的 ELF 找到入口地址 |
| 单步一次后还显示在 `la sp, __stack_top` 那一行 | 一行伪指令可能展开为多条指令，逐条看反汇编才能确认栈指针何时设置完成 |
| 停在 `done` 时 `a0 = 9` | 入口给了 2 和 3，C 函数加上内存中的 4，并按 ABI 把结果放回 `a0` |

如果命令找不到，先按[第 1 章](../lessons/01-setup.md#lab-ch01)核对工具版本。如果 GDB 无法连接，先看 QEMU 终端是否仍在运行、是否报告端口占用，并核对两端端口号。如果断点地址与文中不同，先用 `readelf -h prep.elf` 核对入口，再确认两个终端使用的是同一目录里的 ELF。

