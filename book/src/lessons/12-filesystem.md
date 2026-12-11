<a id="lab-ch12"></a>

## 第 12 章　文件系统、inode 权限字段与重启持久化

> **动手入口：** [本章源码](../../../course/lessons/12-filesystem) · [手动验收](#verify-ch12) · 自动验收 `python3 -m tools.course verify 12`。先想一想：文件名可用之前，磁盘需要先有什么？

第 11 章能读写扇区，但扇区不认识文件名。本章在已经划出的文件区里实现 **CortexFS v1**：用根目录把文件名映射到 inode，用 inode 记录文件的长度、位置、所有者和权限。第一次启动创建两个文件，第二次启动只挂载和读取，再比较两次运行留下的镜像字节。

这是一种教学用磁盘格式，不兼容 FAT 或 ext4。它只有一个根目录，最多 16 个普通文件，每个文件最多 32 KiB；暂不支持子目录、删除、链接和日志。不增加用户态系统调用：这一章在内核中传入两个固定的 UID，第 14 章再接上实际任务身份和用户内存检查。

### 12.1　约定文件区布局

```bash
mkdir -p evidence/ch12
```

顺做时按正文实现，需要补齐时可[对照第 12 章差异](../README.md#reference-patches)。跳章时直接用[本章源码](../../../course/lessons/12-filesystem)进入验收；下文源码链接指向当前章目录。

每个文件系统逻辑块就是一个 512 字节扇区。在 `source/abi/disk_layout.h` 中，文件区为绝对扇区 `[1, 12288)`，所以逻辑块号加 `DISK_FS_FIRST` 才是提交给 virtio-blk 的扇区号。不要在 inode 中混用这两种编号。

| 文件系统逻辑块    | 绝对扇区          | 内容                                    |
| ----------------- | ----------------- | --------------------------------------- |
| 0                 | 1                 | 超级块：签名、版本、块大小与各区的位置  |
| 1                 | 2                 | inode 表：16 个 32 字节记录             |
| 2                 | 3                 | 根目录：16 个 32 字节条目               |
| `[3, 1027)`     | `[4, 1028)`     | 文件数据，每个 inode 固定配 64 个逻辑块 |
| `[1027, 12287)` | `[1028, 12288)` | 文件区剩余空间，v1 不使用               |

扇区 0 仍是上一章的测试扇区。交换区仍从绝对扇区 12288 开始，毋须移动，也不参与本章的挂载。文件系统自己的 `read_blocks()` 和 `write_blocks()` 在换算扇区号前先检查完整的逻辑块区间，不能只依赖块设备的整盘容量检查。

### 12.2　建立超级块、目录项和 inode

在 [`source/fs/fs.c`](../../../course/lessons/12-filesystem/source/fs/fs.c) 中定义磁盘记录。超级块以八字节的 `CORTEXFS` 为签名（没有字符串结束符），后面是八个 32 位整数：版本 `1`、块大小 `512`、文件区块数 `12287`、inode 表块号 `1`、根目录块号 `2`、数据起始块号 `3`、inode 数 `16`、每文件块数 `64`。余下字节保留为 0。

```c
struct fs_inode {
    uint32_t size;
    uint32_t owner;
    uint32_t first_block;
    uint16_t mode;
    uint8_t reserved[18];
};

struct fs_dirent {
    uint32_t inode_no; /* 0 means empty; otherwise the inode table index + 1. */
    char name[FS_NAME_MAX + 1];
};
```

在当前的小端 RV64 目标上，这些定宽整数直接按小端存入镜像。用 `_Static_assert` 检查三种元数据的实际大小都恰好占一块（inode、目录项各按整张表计算），并确认所有数据区间都落在文件区内。宿主机测试用 Python `struct` 的 `<` 显式指定小端，独立核对布局。

目录项记录的是名字和 inode 号；大小、所有者、权限和数据块位置在 inode 中。inode 号从 1 起算，0 表示目录槽为空。根目录只有一张表，本身不占文件 inode。v1 不做动态块分配：第 `i` 个槽（从 0 起算）的固定区间起于 `3 + i * 64`。这样可以直接算出文件的第一个逻辑块，不需要位图；代价是短文件也会占用一个编号和整个预留区间。

`fs_mount()` 依次读入三个元数据块，再决定是否允许写盘：

1. **三个块全零**：写入 v1 超级块，原先全零的 inode 表和目录已经是空表，返回 `FS_FORMATTED`。这里判定的是三个元数据块全零，不是扫描整盘；只给 Cortex-Σ 的实验镜像使用。
2. **超级块与 v1 格式吻合**：检查每个已发布的目录项。inode 号要与槽一致，名字必须在 28 字节字段内结束，同一根目录不能重名。对应 inode 的起始逻辑块必须等于该槽的固定起点，大小不得超过 32 KiB，权限和保留字段也必须合法。全部通过才挂载。
3. **其他情况**：返回 `FS_ERR_CORRUPT`，不把未知格式或损坏元数据当作空盘。尤其不能因为超级块是零，就忽略非空的 inode 表或根目录表。

挂载并不检查文件数据的内容，也不是修复工具。本章把已挂载的目录和 inode 表保留在内核内存；新的 QEMU 进程必须从镜像重新读入，不能沿用前一次启动的内存副本。

### 12.3　按名字创建、读取和替换文件

在 [`source/fs/fs.h`](../../../course/lessons/12-filesystem/source/fs/fs.h) 中声明以下内核接口。这里的 `name` 是根目录下的单个分量，例如 `notes.bin`，不含 `/`；最长 27 字节，不接受 `.`、`..` 等特殊名字。

| 接口                                      | 职责                                                         |
| ----------------------------------------- | ------------------------------------------------------------ |
| `fs_create(name, owner, mode)`          | 找一个空槽，创建空 inode，再把名字写入根目录；不覆盖已有文件 |
| `fs_stat(name, &info)`                  | 返回 inode 号、长度、所有者和模式，不读文件数据              |
| `fs_read(name, uid, offset, dest, len)` | 先检查读权限，再从偏移处读至多 `len` 字节；到 EOF 返回 0   |
| `fs_write(name, uid, src, len)`         | 先检查写权限，再用所给字节替换整个文件；不是追加或按偏移写入 |

创建文件时先写 inode 表，再写根目录块。名字是发布点：如果还没写目录项，查找不会命中这个 inode。有效文件的定位公式如下，其中 `offset` 是文件内部的字节偏移：

```c
uint32_t block = inode->first_block + offset / FS_BLOCK_SIZE;
unsigned int skip = offset % FS_BLOCK_SIZE;
```

`fs_read()` 先排除 `offset >= size`，再把长度截到 `size - offset`。对齐的完整块可以批量读入调用者缓冲区，每批最多八个扇区；不对齐的部分先把单块读进 512 字节临时缓冲区，再拷贝所需字节。以偏移 509 读取 11 字节时，前 3 字节来自一块末尾，后 8 字节来自下一块。

替换文件时先写数据，最后写回 inode 的新长度。不满一块的尾部补零再写盘，读者只会读到 inode 记录的长度。若设备报告写失败，清除内存中的挂载状态，避免继续用可能已和磁盘不同步的表。这一写入顺序不构成事务：数据是原地覆盖的，没有日志或双写，也不保证意外掉电后能恢复。我们验证的是沿用第 11 章 `cache=writethrough` 配置下的**正常退出与重新启动**。

### 12.4　把读写权限放在数据 I/O 之前

CortexFS 的 `mode` 保存常见的三个八进制权限位组，`r` 为 4、`w` 为 2、`x` 为 1。本章只选择所有者位组或其他人位组，不查组，也不使用执行位；UID 0 没有特殊绕过权。匹配所有者就只看所有者位，不因为缺了某个位再退回其他人位。

```c
static int can_access(const struct fs_inode *inode, uint32_t uid, unsigned int access)
{
    /* Owner and other classes only; group bits are stored but not consulted. */
    unsigned int bits = uid == inode->owner ? inode->mode >> 6 : inode->mode;
    return (bits & access) == access;
}
```

`fs_read()` 用 `ACCESS_READ = 4`，`fs_write()` 用 `ACCESS_WRITE = 2`。两者都先查到 inode 并完成授权，再进入读写数据块的循环。拒绝时返回 `FS_ERR_DENIED`（`-5`），不提交数据 I/O，也不修改调用者的读缓冲区。`fs_stat()` 此时不隐藏根目录名字与元数据。

| 文件           | 所有者和模式        | UID 1000 | UID 1001         |
| -------------- | ------------------- | -------- | ---------------- |
| `notes.bin`  | `1000` / `0600` | 可以读写 | 读写均拒绝       |
| `public.txt` | `1000` / `0644` | 可以读写 | 可以读，写入拒绝 |

这些接口接收的是内核信任的 UID 和缓冲区。不能把同一个签名直接暴露为可由用户填写 UID 的系统调用；第 14 章应从当前任务取得身份，并验证或拷贝用户虚拟地址，再调用文件系统。

<a id="verify-ch12"></a>

### 12.5　接入启动并验证两次运行

**动手练习：** 跟踪测试镜像里的一个目录项和 inode，找到它的数据区；解释为什么 `lookup` 成功不代表有读权限。若第二轮仍格式化，先查镜像是否被重置或落盘元数据不被接受。本课验证正常持久化和拒绝路径，不保证任意断电的崩溃一致性。

在 [`source/Makefile`](../../../course/lessons/12-filesystem/source/Makefile) 中编译并链接 `fs.o` 和 `fs_test.o`，把 `FS_DEMO`（默认 `1`）传给 `main.c`。在 `virtio_blk_init()` 之后、`smp_start()` 之前，选择要运行的演示：

```c
#if CORTEX_FS_DEMO
    fs_self_test();
#else
    disk_self_test();
#endif
```

这两个演示互斥。文件系统演示不重写第 11 章的测试扇区或首尾交换槽。它只在文件名不存在时创建文件：`notes.bin` 的 1,317 字节图样跨三个块，`public.txt` 是 25 字节文本，包含换行，不包含 C 字符串的结束符。每次启动都检查 inode 的 UID、模式和长度、访客的访问结果、文件内容、跨块读取和 EOF。演示不会重写同名现有文件来掩盖数据错误。

使用本章独立的 `build/ch12/disk.img`，不要挂载有其他内容的镜像或宿主机块设备：

```bash
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 all
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 qemu
```

首次启动空白镜像时，串口应出现：

```text
[fs] formatted blank CortexFS v1
[fs] created notes.bin (uid=1000 mode=0600)
[fs] created public.txt (uid=1000 mode=0644)
[fs] both inode owners, modes and sizes verified
[fs] visitor denied private read and both writes
[fs] owner read private payload; visitor read public text
[fs] EOF, cross-block read and invalid requests passed
```

看到 `[thread] shared address space reclaimed` 后，按 **Ctrl+A**、**X** 退出，再运行同一个 `qemu` 命令。第二次应出现 `[fs] mounted existing CortexFS v1`，没有格式化或创建消息；权限和内容校验仍要通过。若要重做首次启动，改用一个新的 `DISK` 路径，不覆盖已经验收的镜像。

### 12.6　用宿主机与 GDB 交叉取证

从根目录运行下面的宿主机回归。脚本使用临时镜像，不接触手工运行的 `build/ch12/disk.img`。

```bash
set -o pipefail
python3 -B tests/ch12_fs.py build/ch12/kernel.elf \
  | tee evidence/ch12/fs-regression.log
```

| 实验                                              | 核对结果                                                                       |
| ------------------------------------------------- | ------------------------------------------------------------------------------ |
| 空白元数据首次启动                                | 逐字节比对超级块、根目录、inode 及两份文件；测试扇区、交换区和其余扇区保持原值 |
| 同一张镜像重启                                    | UID、模式、长度和内容仍正确；整个 raw 文件与首次退出后完全一致                 |
| 外来超级块或超级块全零但目录和 inode 非空         | 拒绝挂载；不自动格式化或改写镜像                                               |
| 把 inode 的首块指向交换区，或把两个目录项改成同名 | 拒绝挂载；镜像保持不变                                                         |

在 QEMU 10.2.1 上以上用例均通过。要复跑第 11 章的回归，使用不同的构建目录，避免复用以另一组编译参数生成的 `main.o`：

```bash
make -C source BUILD=../build/ch12-disk-only CPUS=3 FS_DEMO=0 all
python3 -I tests/ch11_disk.py build/ch12-disk-only/kernel.elf
```

为了在 GDB 中看到授权前后的返回值，使用已经写过两个文件的镜像。两个终端分别运行：

```bash
make -C source BUILD=../build/ch12 CPUS=3 FS_DEMO=1 GDB_PORT=12312 qemu-gdb
gdb-multiarch -q build/ch12/kernel.elf
```

在 `fs_read` 入口用 `$a1 == 1001` 只观察访客。`a0` 是文件名地址，`a3` 是目标缓冲区地址，`finish` 显示本次读的返回值：

```gdb
set logging file evidence/ch12/gdb-permissions.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12312
hbreak *fs_read if $a1 == 1001
continue
x/s $a0
p (unsigned int)$a1
p 'fs.c'::root[0]
p 'fs.c'::inodes[0].owner
p/o 'fs.c'::inodes[0].mode
set $dest = $a3
finish
x/1bx $dest
continue
x/s $a0
p (unsigned int)$a1
p 'fs.c'::root[1]
p 'fs.c'::inodes[1].owner
p/o 'fs.c'::inodes[1].mode
finish
detach
set logging enabled off
quit
```

实测第一站是 `notes.bin`，inode 1，所有者 1000、模式 `0600`，返回 `-5`，读缓冲区首字节仍为 `0xee`。第二站是 `public.txt`，inode 2，所有者同为 1000、模式 `0644`，同一个访客读到了 25 字节。脱离 GDB 后，等串口确认线程回收，再退出 QEMU。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

