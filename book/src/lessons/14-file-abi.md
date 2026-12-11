<a id="lab-ch14"></a>

## 第 14 章　系统调用 ABI 扩展、用户内存检查与文件权限

> **动手入口：** [本章源码](../../../course/lessons/14-file-abi) · [手动验收](#verify-ch14) · 自动验收 `python3 -m tools.course verify 14`。先想一想：内核为什么不能把用户指针当普通 C 指针？

第 12 章用内核直接调用 CortexFS，调用者提供可信的 UID 和内核缓冲区。现在把文件操作接到 U 态 `ecall`：内核从当前任务取得 UID，先检查从寄存器收到的名字和缓冲区，再让 CortexFS 检查 inode 权限。两条任务仍共享同一张用户页表，但使用不同的 UID 和文件描述符表。这验证的是内核按调用任务检查文件权限，而不是任务间的内存隔离：已经读入共享地址空间的数据不受 inode 权限保护。

### 14.1　扩展 ABI，不改原有调用编号

```bash
mkdir -p evidence/ch14
```

顺做时按正文实现，需要补齐时可[对照第 14 章差异](../README.md#reference-patches)。跳章时直接用[本章源码](../../../course/lessons/14-file-abi)进入验收；下文源码链接指向当前章目录。

在 [`source/abi/syscall.h`](../../../course/lessons/14-file-abi/source/abi/syscall.h) 增加下面四个编号。`putchar`、`exit`、`yield` 和两个 mutex 调用仍使用 1 到 5；未知编号仍返回 `-ENOSYS`（`-38`）。新调用把编号放在 `a7`，按顺序用 `a0` 到 `a2` 传入参数；通过 `a0` 返回结果或有符号的负错误码。陷阱返回时仍保留其他整数寄存器。

| `a7` | 调用      | `a0`                     | `a1`                                     | `a2`     | 成功结果                     |
| ------ | --------- | -------------------------- | ------------------------------------------ | ---------- | ---------------------------- |
| 6      | `open`  | NUL 结尾的根目录文件名地址 | `ABI_O_READ=1`、`ABI_O_WRITE=2` 或两者 | 不使用     | 文件描述符                   |
| 7      | `read`  | 文件描述符                 | 目标用户缓冲区地址                         | 最大字节数 | 实际读取的字节数，EOF 返回 0 |
| 8      | `write` | 文件描述符                 | 源用户缓冲区地址                           | 字节数     | 完成替换的字节数             |
| 9      | `close` | 文件描述符                 | 不使用                                     | 不使用     | 0                            |

`open` 只打开现有文件，不创建文件，也不隐式截断。名字最长 27 字节（另加一个 NUL）；每次读写最多 4,096 字节。`read` 从该描述符自己的游标开始并按实际读出的字节数前进。`write` 沿用第 12 章的**整文件替换**语义，不是 POSIX 的按游标写入；写成功后读游标归零，写入 0 字节会把文件截为空。0、1、2 留作后续终端 ABI，不在本章的文件描述符表内。

编号、标志、描述符和长度都先按寄存器的完整 64 位值检查，再缩成内部类型。比如 `0x100000003` 不应被截断成有效描述符 3。

### 14.2　由内核记录 UID 和已打开文件

在 [`source/kernel/user.c`](../../../course/lessons/14-file-abi/source/kernel/user.c) 中给每条任务加入一个 `struct file_table`。`thread_init()` 为 A 记录 UID 1000，为 B 记录 UID 1001。U 态不传 UID；即使用户在 `open` 未使用的 `a2` 里填了 1000，内核也仍按调用任务的 UID 判断权限。

[`source/kernel/file_syscall.h`](../../../course/lessons/14-file-abi/source/kernel/file_syscall.h) 为每条任务提供 4 个描述符（3 至 6）。每项记录名字、读写标志和读游标，`flags == 0` 表示空位。新描述符取得最低的空位，游标从 0 开始。关闭只清该任务的表项，退出时清所有表项；在没有删除、改名或链接的 CortexFS v1 中，保存已经验证的名字就足以定位文件。

在 [`source/fs/fs.c`](../../../course/lessons/14-file-abi/source/fs/fs.c) 把原有的 owner/other 模式检查复用于 `fs_check_access()`。`open` 先把名字安全地复制到内核，用 `table->uid` 检查 inode 是否允许**全部**请求的权限，成功后才分配描述符。`read` 和 `write` 还要检查描述符本身的打开方式，CortexFS 在实际读写时继续用同一 UID 检查 inode。即便所有者有权写文件，也不能拿仅以读模式打开的描述符来写。

| 文件              | inode 所有者和模式 | A（UID 1000）       | B（UID 1001）             |
| ----------------- | ------------------ | ------------------- | ------------------------- |
| `notes.bin`     | 1000 / `0600`    | 可以读写            | `open` 申请读或写均拒绝 |
| `public.txt`    | 1000 / `0644`    | 可以读写            | 可读，申请写或读写均拒绝  |
| `roundtrip.bin` | 1000 / `0600`    | 用新 ABI 写入并读回 | 申请写拒绝                |

前两个文件由第 12 章的启动实验准备，第三个是本章的专用目标。在 `FILE_DEMO=1` 时由内核创建缺失的空 `roundtrip.bin`；已有文件必须具有预期所有者和模式，不由启动代码重写。`FILE_DEMO` 默认跟随 `FS_DEMO`；关闭演示不移除这四个调用。

### 14.3　复制用户内存前逐页检查

不能把 `a0` 或 `a1` 强制转换成 C 指针，直接在 S 态解引用它。在 [`source/mm/vm.c`](../../../course/lessons/14-file-abi/source/mm/vm.c) 增加 `vm_user_range_ok()`、`vm_copyin()`、`vm_copyout()` 和 `vm_copyinstr()`，使用当前任务的页表。它们不置 `sstatus.SUM`，而是检查叶 PTE 后，经内核恒等映射访问该页框。

先验证非空范围在 Sv39 的低规范地址区内。`USER_VA_TOP = 1UL << 38` 是上界，不含该地址。下面的减法在 `addr` 已小于上界时才求值，不会先计算可能回绕的 `addr + len`：

```c
if (len == 0) {
    return 1;
}
if (addr >= USER_VA_TOP || len > USER_VA_TOP - addr) {
    return 0;
}
```

然后逐页查询当前地址空间的叶 PTE，不只检查缓冲区首地址：

- 读用户内存（名字、`write` 的源数据）要求 `V/U/R`；写用户内存（`read` 的目标）另要 `W`。有效 PTE 还必须指向内核恒等映射的 RAM 页框。内核 RAM 即使被映射为可读写，如果没有 `U` 也不能用作用户缓冲区。用户代码可读但不可作写入目标。
- 无效 PTE 一般不合法。只有开启分页且地址落在第 13 章明确保留的匿名窗口时，无效 PTE 才代表可按需建立的用户读写页。范围检查只确认这个逻辑权限，不先换入整段。
- 真正复制每一段时才解析当前页；对合法的缺页调用 `vm_pager_fault()`，然后重新检查 PTE。使用内核别名不会让硬件为用户 PTE 更新访问位，所以复制过程显式按需置 `A`，写入时也置 `D`。进入下一页前不缓存旧页框地址：下一次换入可能让它被 Clock 回收。

`vm_copyinstr()` 不先要求整个 28 字节范围可访问。它逐页扫描，遇到第一个 NUL 就结束：名字可以刚好在保护页前结束。检查满 28 字节还没有结束返回 `-ENAMETOOLONG`；若在找到 NUL 前先碰到不可读的页，则返回 `-EFAULT`。

本章仍只在 hart 0 运行用户任务；处理 `ecall` 时本 hart 不切换任务，其他 hart 也不在运行该地址空间。这是“先检查范围，再复制”能安全复用的前提，不是多核并行下的页框固定机制。

### 14.4　用内核缓冲区连接文件系统与用户内存

在 [`source/kernel/file_syscall.c`](../../../course/lessons/14-file-abi/source/kernel/file_syscall.c) 实现新调用。供 CortexFS 使用的是内核栈上的文件名副本和静态的 4 KiB 数据缓冲区，不是用户虚拟地址。`user_syscall()` 只将这四个调用分发到这里，最后仍返回 trap 层算好的 `next_pc`。

| 调用      | 执行顺序                                                                                                                     |
| --------- | ---------------------------------------------------------------------------------------------------------------------------- |
| `open`  | 检查 flags → `copyinstr` → 按任务 UID 检查 inode → 设置描述符                                                           |
| `read`  | 检查描述符、读模式、长度 → 预检**请求的整个目标范围** → `fs_read` 到内核缓冲区 → 只复制实际读取的字节 → 前进游标 |
| `write` | 检查描述符、写模式、长度 → `copyin` 完整源范围 → `fs_write` → 成功后游标归零                                          |
| `close` | 检查描述符有效 → 清空该项的占用标志                                                                                         |

为什么 `read` 要先预检整段？例如从共享页末尾 `0x20004ffc` 读 8 字节，前 4 字节在页内，后 4 字节落入保护页。这个调用应该在文件 I/O 和用户复制前失败，让前 4 字节和文件游标保持原样，而不是把前 4 字节写完才报错。相反，向 `0x20010ff8` 读取 32 字节也会跨页，但两页都属于匿名窗口，允许换入后复制。预检防止权限或地址错误导致的部分写入，不承诺复制的原子性：若实际复制时后续页无法换入，前面已复制的字节不会回滚，文件游标仍不前进。

`fs_check_access()` 和数据操作返回的是内核文件系统自己的错误，不直接穿透 ABI。例如 `FS_ERR_DENIED` 转换为 `-EACCES`，而不是把它的内部数值 `-5` 当成 ABI 的 I/O 错误。

| ABI 错误                                  | 例子                                               |
| ----------------------------------------- | -------------------------------------------------- |
| `-EBADF`（`-9`）                      | 失效或未打开的描述符、用只读描述符请求写入         |
| `-EACCES`（`-13`）                    | 请求的打开权限不符合 inode，或文件层重新检查时拒绝 |
| `-EFAULT`（`-14`）                    | 内核地址、非规范地址、未映射保护页、只读的输出页   |
| `-EINVAL`（`-22`）                    | 未知打开标志、超出单次 I/O 限制、无效名字          |
| `-EMFILE`（`-24`）                    | 当前任务的四个描述符已用完                         |
| `-ENAMETOOLONG`（`-36`）              | 已读取 28 字节却没有找到 NUL                       |
| `-ENOENT` / `-EIO`（`-2` / `-5`） | 文件不存在 / 文件层 I/O 失败                       |

<a id="verify-ch14"></a>

### 14.5　用真实 U 态调用验收

**动手练习：** 找出 `file_read` 的目标检查和成功时的偏移更新；在 `file_test.c` 定位拒绝复制后不会吞掉下一段数据的用例，区分 `EFAULT`（内存）与 `EACCES`（文件权限）。若来宾 panic 而非返回 ABI 错误，先定位绕过用户范围检查的路径。

在 [`source/user/file_test.c`](../../../course/lessons/14-file-abi/source/user/file_test.c) 中用 freestanding C 编写测试。`syscall3()` 用固定寄存器变量传参，`ecall` 带 `memory` clobber，以免编译器把缓冲区读写移过调用。Make 将 `file_test.o` 放在用户链接列表中，`user.ld` 把其 `.text` 和只读数据一起装入现有的用户代码页；测试的可写局部变量仍在各自的用户栈上。

- A 先用只读描述符检查 `notes.bin`。用内核 RAM、只读代码页、非规范地址和跨保护页地址作输出都应失败；随后一次合法读取必须仍从文件偏移 0 开始。开启分页时，合法输出跨两个匿名页，打开 `roundtrip.bin` 的名字也跨页。空文件时通过 `write` 写入前 32 字节的样本，再读回；重启后已有文件则直接读取验证，不重写样本。源缓冲区指向内核 RAM 或跨保护页的写入请求必须被拒绝。
- B 尝试用额外参数冒充 UID 1000，不能打开 `notes.bin`。B 能读 `public.txt`，但不能以写方式打开它，也不能用只读描述符写。两次打开公共文件，游标互不干扰。用满四个描述符、关闭再查旧描述符，也要得到对应的错误码。

测试失败时把出错的 `CHECK` 所在行号作为该任务的退出状态；串口以十六进制输出。正常应看到两个任务的 `status=0x00` 和 `[thread] shared address space reclaimed`，两条退出记录的先后顺序不限。

```bash
make -C source BUILD=../build/ch14 CPUS=3 all
make -C source BUILD=../build/ch14 CPUS=3 qemu
```

用 `build/ch14/disk.img` 的独立实验镜像。首次空镜像会创建 `roundtrip.bin`，在 QEMU 退出后保留文件。看到线程回收后按 **Ctrl+A**、**X** 退出，再执行同一个 `qemu` 命令可观察已有镜像重新挂载。不要让镜像指向宿主机的真实块设备。

运行宿主机回归可同时验证分页和固定页模式。脚本在临时镜像中预置上一章文件，逐字节核对新增文件的目录项、inode 和 32 字节数据，确认原来两个文件及文件区的其他字节不变：

```bash
make -C source BUILD=../build/ch14-pinned CPUS=3 PAGING_DEMO=0 all
set -o pipefail
python3 -B tests/ch14_files.py build/ch14/kernel.elf \
  --pinned-kernel build/ch14-pinned/kernel.elf \
  | tee evidence/ch14/file-syscalls.log
```

在 QEMU 10.2.1 上，首启、同镜像重启和关闭分页这三组均通过。分页模式观察到系统调用期间额外的换入，退出时槽和页框仍全部回收；关闭分页时交换区字节没有改变。用本章代码复跑第 11 至 13 章时，在各自的构建命令额外设置 `FILE_DEMO=0`，并保留各章所需的 `PAGING_DEMO`、`PAGING_FAULT_TEST` 和 `FS_DEMO` 设置，避免新演示修改旧用例的镜像预期。

### 14.6　用 GDB 比较被拒绝和合法的调用

启动 QEMU 的终端与另一个终端分别运行：

```bash
make -C source BUILD=../build/ch14 CPUS=3 GDB_PORT=12314 qemu-gdb
gdb-multiarch -q build/ch14/kernel.elf
```

第一次跟踪带有额外 UID 参数的 `open`。在 `file_syscall` 的 C 函数入口，`a0` 指向内核文件表，`a3` 是调用号，`a4` 指向陷阱帧保存的参数。`finish` 回到 `user_syscall`，实际返回 `-13`：内核看到的 UID 是 1001，不是用户寄存器中的 1000。

```gdb
set logging file evidence/ch14/gdb-file-syscalls.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12314
hbreak *file_syscall if $a3 == 6 && ((unsigned long *)$a4)[2] == 1000
continue
p ((struct file_table *)$a0)->uid
p/d ((unsigned long *)$a4)[1]
p/d ((unsigned long *)$a4)[2]
finish
detach
set logging enabled off
quit
```

第一次脱离 GDB 后，等串口出现线程回收信息，再退出并重新启动 QEMU 与 GDB。第二次独立跟踪 A，不依赖两条任务的调度先后。被拒绝的 `read` 请求向 `0x20004ffc` 复制 8 字节，`vm_user_range_ok` 返回 0。继续 `finish` 到 `user_syscall` 时看到 `-14`；本章编译产物中间有一个内联帧，需再 `finish` 两次。接着观察合法的 32 字节跨页读取，在 `swap_read` 停点通过栈回溯看到 `vm_copyout → copy_user → user_chunk → vm_pager_fault → swap_read`。

```gdb
set logging file evidence/ch14/gdb-file-syscalls.log
set logging overwrite off
set logging enabled on
target remote 127.0.0.1:12314
hbreak *vm_user_range_ok if $a2 == 0x20004ffc && $a3 == 8 && $a4 == 1
continue
p/x $a2
p/d $a3
finish
finish
finish
disable 1
hbreak *vm_copyout if $a2 == 0x20010ff8
continue
p/x $a2
p/d $a4
x/8bx $a3
disable 2
hbreak *swap_read
continue
p/d $a0
bt 7
detach
set logging enabled off
quit
```

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

