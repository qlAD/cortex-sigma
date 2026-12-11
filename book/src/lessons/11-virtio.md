# 第四篇　磁盘文件、换页与权限

<a id="patch-labs"></a>

第 11–14 章的代码片段用于讲解寄存器、磁盘格式和控制流，需要整章代码时直接打开各章源码目录。顺做读者可[比较前后两章](../README.md#reference-patches)，验证通过后再应用到自己的仓库，不能用参考代码强制覆盖自定义实现。

<a id="lab-ch11"></a>

## 第 11 章　virtio-blk、磁盘镜像与交换区接口

> **动手入口：** [本章源码](../../../course/lessons/11-virtio) · [手动验收](#verify-ch11) · 自动验收 `python3 -m tools.course verify 11`。先想一想：怎样证明字节到过磁盘，而不只在内存缓冲区里？

前十章的用户程序随内核一起装载，断电后也没有需要保留的运行数据。本章给 QEMU `virt` 接上一张 raw 镜像。内核在 S 态通过 virtio-mmio 向 `virtio-blk` 提交读写请求，再把连续八个扇区封装成一个 4 KiB 交换槽。我们先用一个测试扇区验证重启后还能读到写入的数据，不在本章格式化文件区，也不把任何用户页换出。

### 11.1　划分磁盘

```bash
mkdir -p evidence/ch11
```

顺做时按正文实现，需要补齐时可[对照第 11 章差异](../README.md#reference-patches)。跳章时直接用[本章源码](../../../course/lessons/11-virtio)进入验收；下文源码链接指向当前章目录。

这里的扇区是 virtio-blk ABI 规定的 **512 字节**单位，不是宿主机文件系统的块大小。8 MiB 等于 16,384 个扇区。区间采用左闭右开，`end` 本身不属于该区间。传输与设备约定见 [OASIS Virtio 1.2](https://docs.oasis-open.org/virtio/virtio/v1.2/virtio-v1.2.html)。

| 用途     | 绝对扇区区间       | 内容                                                     |
| -------- | ------------------ | -------------------------------------------------------- |
| 测试扇区 | `[0, 1)`         | 写入测试图样，重启时直接读取                             |
| 文件区   | `[1, 12288)`     | 本章不读写；第 12 章的文件系统逻辑块 0 从绝对扇区 1 开始 |
| 交换区   | `[12288, 16384)` | 2 MiB，包含 512 个 4 KiB 槽                              |

把边界放进 [`source/abi/disk_layout.h`](../../../course/lessons/11-virtio/source/abi/disk_layout.h)，让文件区和交换区共享同一份布局约定，不在各模块里重复填写扇区数字。

```c
#define DISK_SCRATCH_SECTOR  0ul
#define DISK_FS_FIRST        1ul
#define DISK_FS_END          12288ul
#define DISK_SWAP_FIRST      DISK_FS_END
#define DISK_SWAP_END        16384ul
```

修改 [`source/Makefile`](../../../course/lessons/11-virtio/source/Makefile)，让默认 `all` 成为内核与镜像的构建入口，`qemu` 和 `qemu-gdb` 也依赖 `disk`。在 `.PHONY` 中加入 `disk`，镜像只在目标路径不存在时以独占创建模式 `xb` 建立：

```makefile
DISK ?= $(BUILD)/disk.img
QEMU_DISK = -global virtio-mmio.force-legacy=false \
    -drive if=none,id=cortex-disk,format=raw,cache=writethrough,file="$(DISK)" \
    -device virtio-blk-device,drive=cortex-disk

all: $(KERNEL) disk

disk: | $(BUILD)
	test -e "$(DISK)" || python3 -c 'import sys; open(sys.argv[1], "xb").truncate(8 * 1024 * 1024)' "$(DISK)"
```

在两个 QEMU 目标的命令中加入 `$(QEMU_DISK)`。`-drive if=none` 只创建后端，`-device virtio-blk-device` 才把它接到 virtio-mmio 总线上。`virtio-mmio.force-legacy=false` 显式使用现代传输；旧版 MMIO 和 PCI 设备都不是本章的目标。`cache=writethrough` 用于本章的重启实验；驱动未协商 `FLUSH`，实验也不模拟突然掉电或提供文件系统崩溃一致性保证。

请使用 `build/` 下的实验镜像，不要把 `DISK` 指向真实块设备、宿主机文件或其他系统的磁盘镜像。启动自测会写测试扇区和首尾交换槽。按本章命令运行时，默认镜像在 `build/ch11/disk.img`，`build/` 已被 Git 忽略。要重新做首启实验，换一个尚不存在的 `DISK` 路径，不要覆盖已写入的镜像。

### 11.2　在 Sv39 下发现并初始化设备

QEMU `virt` 在 `0x10001000` 到 `0x10008000` 布置八个 virtio-mmio 槽，每槽占一页。只把 UART 映射到页表还不够：开启 `satp` 后，读这些设备寄存器也需要映射。在 [`source/mm/vm.c`](../../../course/lessons/11-virtio/source/mm/vm.c) 的 `vm_init()` 中，紧接 UART 映射加入：

```c
for (unsigned int i = 0; i < VIRTIO_MMIO_SLOTS; ++i) {
    unsigned long pa = VIRTIO_MMIO_BASE + i * VIRTIO_MMIO_STRIDE;
    map_page(root, pa, pa, PTE_R | PTE_W);
}
```

这些常量定义在 [`source/drivers/virtio_blk.h`](../../../course/lessons/11-virtio/source/drivers/virtio_blk.h)，步长为 `0x1000`。PTE 不置 `U` 或 `X`：这是内核对设备寄存器的读写窗口，不能交给用户态，也不从这里取指。设备可能被接到任意空槽，不把某次实验的基址写死在驱动里。

在 [`source/drivers/virtio_blk.c`](../../../course/lessons/11-virtio/source/drivers/virtio_blk.c) 实现 `virtio_blk_init()`。寄存器按 32 位访问，状态位累加写回 `Status`，不要每一步把前面已置的位清掉。

| 顺序 | 操作                                                            | 检查                                                                                     |
| ---- | --------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| 1    | 扫描八个槽                                                      | `MagicValue == 0x74726976`，`DeviceID == 2`（块设备），`Version == 2`（现代 MMIO） |
| 2    | `Status = 0` 复位，再依次加上 `ACKNOWLEDGE`、`DRIVER`     | 等设备确认 `Status` 回到 0 才开始协商                                                  |
| 3    | 选择设备特性低、高两页；把支持的位写入对应驱动特性页            | 拒绝只读设备，只接受第 32 位 `VIRTIO_F_VERSION_1`，即高页的第 0 位                     |
| 4    | 加上 `FEATURES_OK`                                            | 读回确认设备没有清掉该位                                                                 |
| 5    | 选择队列 0，配置 8 项 split virtqueue，并填写三块队列的物理地址 | `QueueNumMax >= 8` 且队列未启用；最后置 `QueueReady`、`DRIVER_OK`                  |
| 6    | 读取设备配置中的 64 位 `capacity`                             | 先后读取两次 `ConfigGeneration`；只有代数一致时才采纳低、高两半拼成的容量              |

MMIO 寄存器用于通知设备，不搬运扇区内容。设备通过 DMA 访问内存中的 descriptor table、available ring 和 used ring。队列地址分别写到 `0x080`、`0x090`、`0x0a0` 开始的一对低、高地址寄存器。当前内核把 RAM 恒等映射，队列、请求头、状态字节和 bounce buffer 都是内核 RAM 中的静态对象，因此这些对象的内核地址就是设备要用的来宾物理地址。这个等式不适用于任意虚拟地址，更不适用于用户指针。

### 11.3　用三个描述符完成一次扇区请求

本章只让 hart 0 在启动期使用磁盘。同一时刻最多有一个在途请求，因此可以重复使用描述符 0、1、2；暂不实现队列锁、中断处理或阻塞式 I/O。descriptor table、available ring 和 used ring 分别至少按 16、2、4 字节对齐。

| 描述符 | 内容                                                         | 设备视角的访问方向                                                                                            |
| ------ | ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------- |
| 0      | 16 字节请求头：`type`、`reserved`、绝对扇区号 `sector` | 设备读；设置 `NEXT`                                                                                         |
| 1      | `count * 512` 字节数据                                     | `BLK_OUT` 写盘时设备读；`BLK_IN` 读盘时设备写，所以只在读盘请求上设置 `DESC_WRITE`；两者都设置 `NEXT` |
| 2      | 1 字节完成状态                                               | 设备写；设置 `DESC_WRITE`，不设 `NEXT`                                                                    |

`virtio_blk_read()` 和 `virtio_blk_write()` 返回 0 表示成功，返回 `-1` 表示参数越界或传输失败。一次请求限 1 到 8 个扇区。边界判断先排除 `sector >= capacity`，再比较 `count > capacity - sector`，避免用可能发生溢出的 `sector + count` 做判断。写盘先把调用者的数据复制到 bounce buffer，读盘只在设备成功完成后再把数据复制给调用者。

`transfer()` 填好三个描述符后，发布描述符链的首项 0。写入 available ring 的槽位，再更新 `avail.idx`，最后通知队列 0：

```c
uint16_t offered = avail.idx;
avail.ring[offered % QUEUE_SIZE] = 0;
io_fence();
avail.idx = (uint16_t)(offered + 1);
io_fence();
write_reg(MMIO_QUEUE_NOTIFY, 0);
```

`io_fence()` 执行 RISC-V `fence iorw, iorw`，同时用 `memory` clobber 约束编译器。第一个屏障保证设备看到新索引时描述符已发布，第二个保证通知不会先于索引对设备可见。索引按 16 位递增，访问队列数组时才对队列长度取模。

设备完成后推进 `used.idx`。驱动轮询这个 `volatile` 字段，观察到变化后先执行屏障，再读取完成项、状态和数据。因为只有一个在途请求，`used.idx` 应刚好前进一项，完成项的 `id` 必须是描述符链首项 0。状态字节为 0 才算成功；一次成功写盘的 `used.len` 是 1，一次成功读取 4 KiB 的 `used.len` 是 4,097。这些长度只计算**设备写回**的字节，不计请求头，也不计设备读走的写盘数据。

这里没有启用 PLIC 的设备中断。驱动在 available ring 设置抑制完成通知的标志（它是提示），如果 MMIO 中仍有完成通知，则在轮询收尾时确认清除。超时直接停在断言，而不是返回后复用队列：超时时设备可能仍持有这些 DMA 缓冲区，只有重置并确认设备不再访问后才能安全继续。

### 11.4　把一个交换槽映射到八个扇区

新增 [`source/mm/swap.h`](../../../course/lessons/11-virtio/source/mm/swap.h) 和 [`source/mm/swap.c`](../../../course/lessons/11-virtio/source/mm/swap.c)。`PAGE_SIZE / BLK_SECTOR_SIZE == 8`，槽数量由交换区长度除以每槽扇区数得出。`swap_read()` 和 `swap_write()` 总是传输整整一页，使用同一个绝对扇区换算：

```c
static uint64_t slot_sector(unsigned long slot)
{
    return DISK_SWAP_FIRST + slot * SWAP_SECTORS_PER_SLOT;
}

int swap_read(unsigned long slot, void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_read(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}

int swap_write(unsigned long slot, const void *page)
{
    if (slot >= SWAP_SLOT_COUNT) {
        return -1;
    }
    return virtio_blk_write(slot_sector(slot), SWAP_SECTORS_PER_SLOT, page);
}
```

槽 0 对应扇区 `[12288, 12296)`，槽 511 对应 `[16376, 16384)`。必须在换算前检查槽号，不能把这项检查交给块设备：即使镜像比 8 MiB 大，槽 512 也不属于交换区。槽号的分配、回收与页表更新留给第 13 章，`swap_write()` 不改变任何 PTE，调用者也必须自己保证缓冲区至少有一页。

<a id="verify-ch11"></a>

### 11.5　接入启动并验证镜像字节

**动手练习：** 计算第 511 槽的首末扇区，解释即使硬盘容量还有余量，为什么也拒绝第 512 槽。找不到合适设备时查 `virtio-mmio.force-legacy=false`；队列卡住时查描述符方向、地址单位、发布与通知顺序。绝不指向真实磁盘。验证器使用自己临时镜像，不接触 Make 自动创建的那张盘。

在 [`source/kernel/main.c`](../../../course/lessons/11-virtio/source/kernel/main.c) 的 `s_main()` 中，保留原来的 Sv39 缺页故障开关；在它之后、`smp_start()` 之前加入：

```c
virtio_blk_init();
disk_self_test();
smp_start();
user_run();
```

把 `virtio_blk.o`、`swap.o`、`disk_test.o` 加入 Makefile 的 `OBJECTS`，并为各自的源文件和头文件添加依赖。构建方式仍与第 10 章相同。

[`source/kernel/disk_test.c`](../../../course/lessons/11-virtio/source/kernel/disk_test.c) 先检查设备容量覆盖整个布局，然后分配一页临时内存，避免把 4 KiB 数组压进只有 4 KiB 的启动栈。测试扇区为空时，写入确定的图样再读回；如果已经是该图样，则对该扇区只读不写，确认不是靠启动时重写才得到正确数据。遇到其他内容就停在断言，不覆盖未知扇区。首尾两个交换槽先写入不同的整页图样，再分别读回，避免单个槽立即写后读掩盖两个槽实际指向同一个扇区的问题。最后验证越界请求返回 `-1` 并归还临时页。

```bash
make -C source BUILD=../build/ch11 CPUS=3 all
make -C source BUILD=../build/ch11 CPUS=3 qemu
```

用新镜像启动时，串口应依次出现：

```text
[disk] modern virtio-blk ready; image has at least 8 MiB
[disk] scratch sector written and read back
[swap] first and last slots passed 4 KiB read/write
[disk] out-of-range sectors and swap slots rejected
```

等到第 10 章的 `[thread] shared address space reclaimed` 出现后，按 **Ctrl+A**、**X** 退出 QEMU。用相同命令再次启动，第二行应换成 `[disk] scratch sector retained from a previous boot`。

也可以从项目根目录运行 [`tests/ch11_disk.py`](../../../course/lessons/11-virtio/tests/ch11_disk.py) 捕获完整证据。脚本启动实际的 QEMU 内核，但全程使用自己的临时镜像，不接触手工实验的 `build/ch11/disk.img`。它逐字节比较 raw 文件，检查文件区两端的哨兵以及未写入的扇区，不只检查串口是否打印成功。

```bash
set -o pipefail
python3 -I tests/ch11_disk.py build/ch11/kernel.elf \
  | tee evidence/ch11/disk-regression.log
```

| 情况               | 验收结果                                               |
| ------------------ | ------------------------------------------------------ |
| 8 MiB 镜像首次启动 | 测试扇区、首尾交换槽内容符合预期；其余扇区逐字节不变   |
| 同一镜像重启       | 读取上次写入的测试扇区；三核同步和用户线程回收仍通过   |
| 镜像尾部多出 4 KiB | 槽 512 仍然被拒绝，镜像尾部哨兵不变                    |
| 1 MiB 镜像         | `disk image too small`，镜像字节不变                 |
| 不挂载镜像         | `virtio-blk device not found`，而不是挂在 I/O 等待中 |

### 11.6　用 GDB 检查一次写页和一次读页

用手工实验的 8 MiB 镜像启动，两个终端分别运行：

```bash
make -C source BUILD=../build/ch11 CPUS=3 GDB_PORT=12311 qemu-gdb
gdb-multiarch -q build/ch11/kernel.elf
```

在 GDB 中，用 `$a1 == 8` 跳过单扇区测试，停在第一个整页写入和第一个整页读取上。`finish` 等待当前请求完成，返回后再检查描述符和 used ring。

```gdb
set logging file evidence/ch11/gdb-virtio.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12311
hbreak *disk_self_test
continue
p/x mmio_base
p capacity
p avail.idx
p used.idx
disable 1
hbreak *virtio_blk_write if $a1 == 8
continue
finish
p header
p desc[1].flags
p avail.idx
p used.idx
p used.ring[(used.idx - 1) % 8].len
p status_byte
disable 2
hbreak *virtio_blk_read if $a1 == 8
continue
finish
p header
p desc[1].flags
p avail.idx
p used.idx
p used.ring[(used.idx - 1) % 8].len
p status_byte
detach
set logging enabled off
quit
```

本章在 QEMU 10.2.1 上实测。设备出现在 `0x10008000`，容量为 16,384 个扇区，初始化后两个队列索引均为 0。观察到的两次请求都访问槽 0，且状态均为 0：

| 请求       | `header.type` | `header.sector` | 数据描述符 `flags`      | `used.len` |
| ---------- | --------------- | ----------------- | ------------------------- | ------------ |
| 4 KiB 写盘 | 1               | 12288             | 1（`NEXT`）             | 1            |
| 4 KiB 读盘 | 0               | 12288             | 3（`NEXT` + `WRITE`） | 4097         |

使用已经写过测试扇区的镜像时，两次完成的 `avail.idx` 与 `used.idx` 分别同为 2 和 4。新镜像会额外写入并读回测试扇区，绝对索引会不同；要核对的是每次请求返回时两者一致。脱离 GDB 后等线程回收，再从 QEMU 退出。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

