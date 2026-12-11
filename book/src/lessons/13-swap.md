<a id="lab-ch13"></a>

## 第 13 章　缺页、交换槽与真实页面置换

> **动手入口：** [本章源码](../../../course/lessons/13-swap) · [手动验收](#verify-ch13) · 自动验收 `python3 -m tools.course verify 13`。先想一想：另三页到哪里去了？

第 11 章的 `swap_read()` 和 `swap_write()` 能搬运一整页，但当时只是用内核测试缓冲区验证磁盘。现在让 **U 态访存指令**触发缺页：用户程序写满 6 个匿名页，内核只允许其中 3 页同时驻留。超过配额时，Clock 选出牺牲页，把它写入交换区，再交还页框。用户再次读取该页时，内核从磁盘恢复内容并重试原指令。

### 13.1　限定换页范围

```bash
mkdir -p evidence/ch13
```

顺做时按正文实现，需要补齐时可[对照第 13 章差异](../README.md#reference-patches)。跳章时直接用[本章源码](../../../course/lessons/13-swap)进入验收；下文源码链接指向当前章目录。

在 [`source/abi/user_layout.h`](../../../course/lessons/13-swap/source/abi/user_layout.h) 中加入匿名窗口的地址、页长和页数。页从 0 编号：第 0 页起于 `0x20010000`，第 5 页起于 `0x20015000`，`0x20016000` 已在窗口之外。

```c
#define USER_PAGE_BYTES  4096
#define USER_ANON_VA     0x20010000
#define USER_ANON_PAGES  6
#define USER_ANON_END    (USER_ANON_VA + USER_ANON_PAGES * USER_PAGE_BYTES)
```

用户代码、共享互斥演示页、两条用户栈以及页表均固定驻留，不计入匿名页配额。匿名窗口与这些固定用户映射使用同一张 Sv39 叶页表，因此启动时只需要留出六个空 PTE，不分配六个页框。这里的压力来自**每地址空间 3 页的匿名驻留配额**，不是让整机耗尽物理内存。

仍只有 hart 0 调度用户线程。换页在 S 态异常处理期间同步轮询磁盘；此时本 hart 不切换用户线程，其他 hart 也不运行同一地址空间。因此本章只做本地 TLB 刷新，不引入跨 hart 的页表锁或 TLB shootdown。

### 13.2　给每个匿名页记录一种状态

在 [`source/mm/vm.h`](../../../course/lessons/13-swap/source/mm/vm.h) 中定义 `struct vm_pager`，由 `struct address_space` 持有。两条线程共享地址空间，也就共享驻留配额、Clock 指针和交换槽记录。`backing[i]` 为 0 表示没有交换副本，为 `slot + 1` 表示拥有编号为 `slot` 的槽。这样真实的槽 0 不会与“没有槽”混淆。

| 匿名页状态 | 叶 PTE                    | `backing[i]` | 下一次读写                                   |
| ---------- | ------------------------- | -------------- | -------------------------------------------- |
| 尚未触碰   | 无效                      | 0              | 分配一个清零页框                             |
| 驻留       | 有效，`U/R/W`，无 `X` | 0              | 由硬件访问；`A=0` 时由硬件或内核记录新访问 |
| 已换出     | 无效                      | `slot + 1`   | 从对应交换槽读取一整页                       |

不要从 `V=0` 推断应当返回零页：**未访问过**和**数据已在磁盘上**在硬件看来都缺页，但软件必须区别处理。槽号存进内核侧表，不编码到 PTE。分配物理页仍用第 5 章的 `page_alloc()`，它会清零页框，即使取到的是刚被换出的旧页框。

在 [`source/mm/swap.c`](../../../course/lessons/13-swap/source/mm/swap.c) 中添加 `swap_slot_alloc()`、`swap_slot_free()` 和 `swap_slots_used()`。共有 512 个槽，位图中一位表示一个槽是否被占用。分配时从低编号起找空位；释放时检查编号在界内、确实被占用，再清掉该位。整页 I/O 仍调用上一章的接口：

```text
绝对扇区号 = DISK_SWAP_FIRST + slot * SWAP_SECTORS_PER_SLOT
每次传输   = 8 扇区 = 4 KiB
```

位图只存在于本次启动的内核内存里。释放槽不等于擦除磁盘上的旧字节；槽未被重新分配前，任何匿名页都不再引用它。换页数据不是重启后可以恢复的文件。不改变文件区 `[1, 12288)` 或交换区 `[12288, 16384)` 的边界。

### 13.3　从 U 态缺页回到同一条指令

在 [`source/kernel/trap.c`](../../../course/lessons/13-swap/source/kernel/trap.c) 中，只把 `from_user != 0` 的 **load page fault（13）**和 **store/AMO page fault（15）**交给 `user_page_fault(stval)`，再由它定位当前线程的共享地址空间。`vm_pager_fault()` 检查 `stval` 落在匿名窗口内，向下对齐到目标页。窗口外的缺页、取指缺页和 S 态缺页仍进入原有的 CSR 打印与 panic 路径。

```c
if (frame->from_user != 0 &&
    (cause == CAUSE_LOAD_PAGE_FAULT || cause == CAUSE_STORE_PAGE_FAULT)) {
    __asm__ volatile ("csrr %0, stval" : "=r"(value));
    if (user_page_fault(value)) {
        return; /* Retry the original instruction at sepc. */
    }
}
```

这里不要像 `ecall` 一样给 `sepc` 加 4。访存指令还没有完成；trap 入口保留了它的寄存器上下文，`sret` 之后应该重试该指令，而不是跳过它。对于缺少有效 PTE 的请求，分配页框前先检查匿名驻留配额：已经有 3 页驻留就必须先换出一页。

### 13.4　用 Clock 清访问位、写盘并回收页框

[`source/mm/vm.c`](../../../course/lessons/13-swap/source/mm/vm.c) 的 `evict_anon()` 从 `hand` 开始绕六个匿名页扫描，检查后指针前进一格，跳过无效 PTE。遇到仍有 `A=1` 的驻留页，清掉 `A` 并执行针对该 VA 的 `sfence.vma`，给它一次机会。刷新不可省略：否则旧的 TLB 翻译可能继续命中，后续访存不一定会重新设置内存中 PTE 的 `A`。遇到 `A=0` 的驻留页才选为牺牲页。

默认 QEMU 会在后续访问时由硬件置回 `A`。开启 Svade 时，对 `A=0` 的有效 PTE 访问改为触发缺页。此时只有当 PTE 仍是本窗口预期的用户可读写、不可执行叶表项时，`vm_pager_fault()` 才置回 `A`、刷新并重试；这条路径**不分配页框，也不读盘**。映射时预置 `D`，本章不做脏页跟踪，换出总是写整页。

换出时的顺序是：

1. 分配一个空槽，通过内核恒等映射取得牺牲页的物理地址，将 4 KiB 写入该槽。
2. **写成功后**记录 `backing[index] = slot + 1`，把牺牲页的 PTE 清为 0。
3. 对牺牲页 VA 执行 `sfence.vma va, zero`，然后 `page_free()`，减少驻留数。不能先释放页框，再让用户保留指向旧页框的翻译。

```c
pager->backing[index] = (unsigned int)slot + 1;
*pte = 0;
fence_page(anon_va(index));
page_free(frame);
--pager->resident;
++pager->swap_outs;
```

换入时先按同一配额取得页框。若 `backing` 非零，从对应槽把完整内容读入；成功后再建立 `U/R/W`、无 `X` 的 PTE 并刷新该 VA。最后释放旧槽并清零侧表。为新牺牲页申请槽发生在释放待换入旧槽**之前**，不能让新写入覆盖还未读出的内容。没有可用槽或磁盘报错时，本章明确停机，不假装一次空白映射就能恢复旧数据。

### 13.5　从用户程序制造压力，最后归还资源

在 [`source/user/paging.S`](../../../course/lessons/13-swap/source/user/paging.S) 编写 U 态测试，并在 [`source/user/hello.S`](../../../course/lessons/13-swap/source/user/hello.S) 中让线程 A 在释放互斥锁后调用它。线程 B 仍运行原来的互斥验证，不接触匿名窗口。没有增加系统调用或让内核替用户访问这些页。

1. 先向第 0 页写一个零，单独验证首次 store 缺页；其余页第一次触碰用 load。对每个 64 位字先检查零，再写 `((页号 + 1) << 32) | (页内字序号 + 1)`。不同页、不同位置都能区分。
2. 第 3 页填满时，第一次 Clock 扫描已清除第 1 页的 `A`，但还没换出第 1 页。此时再读它一次，使它在下一轮获得第二次机会。下一次选择的是第 2 页，不是第 1 页。
3. 六页全部写入后，再从第 0 页起读回每个字。共有 3,072 个字；任何错位或缺失都不会打印成功消息。

当最后一条引用该地址空间的线程退出，先切回内核页表，再执行 `vm_pager_destroy()`。它释放仍驻留的匿名页框和仍占用的交换槽，之后 `vm_space_destroy()` 才释放原来的固定用户页和页表。验收不只看一个计数器归零：还逐位数交换槽，并把页分配器的在用页总数与进入用户态之前的快照比较。

在 [`source/Makefile`](../../../course/lessons/13-swap/source/Makefile) 中让 `PAGING_DEMO` 同时传给 `kernel/user.c` 和 `user/hello.S`；启用时把 `paging.o` 按顺序链接到 `hello.o` 后面，入口仍为 `_user_start`。`PAGING_FAULT_TEST` 只改变分页测试程序，正常值为 `0`。开关取值不同的内核用不同的 `BUILD` 路径。

<a id="verify-ch13"></a>

### 13.6　启动并逐字节检查实际交换区

**动手练习：** 对照日志和 `evict_anon`，解释为什么负载完成、尚未清理时 `out - in = 3`，以及为什么这不能说明退出后泄漏了三个槽。第 17 章会用后续引入的基准接口改变预算。来宾读回成功但宿主发现盘面字节不对时，先检查 PPN 和扇区单位，而不是先更改负载。

```bash
make -C source BUILD=../build/ch13 CPUS=3 PAGING_DEMO=1 all
make -C source BUILD=../build/ch13 CPUS=3 PAGING_DEMO=1 qemu
```

等待 `[thread] shared address space reclaimed`，用 **Ctrl+A**、**X** 退出。线程 A 和 B 的退出顺序可以变化，状态都应为 `0x00`。在默认 QEMU 10.2.1 上本章得到：

```text
[paging] anonymous window armed; resident budget=3
[user] all anonymous words verified after paging
[paging] zero=6 in=6 out=9 peak=3 second-chance=12 access-faults=0
[paging] resident=0 slots=0; physical pages returned
```

再分别构建窗口越界和不可执行页两个负例：

```bash
make -C source BUILD=../build/ch13-guard CPUS=3 PAGING_FAULT_TEST=1 all
make -C source BUILD=../build/ch13-nx CPUS=3 PAGING_FAULT_TEST=2 all
set -o pipefail
python3 -B tests/ch13_paging.py build/ch13/kernel.elf \
  build/ch13-guard/kernel.elf build/ch13-nx/kernel.elf --svade \
  | tee evidence/ch13/paging-regression.log
```

脚本给临时镜像预置第 12 章的文件和独立的交换区哨兵。启动真实内核后，检查所有变化的交换槽是否包含逐字节吻合的用户页，确认文件区和测试扇区完全不变。它没有使用手工实验的 `build/ch13/disk.img`。

| 用例                          | 实测结果                                                                                         |
| ----------------------------- | ------------------------------------------------------------------------------------------------ |
| 默认 CPU 完整分页             | 6 次按需零页，9 次换出、6 次换入，峰值 3 页；磁盘上 4 个被写过的槽都是真实页图样，退出时占用为 0 |
| `--svade`                   | 仍通过完整读回；另有 1 次 `A=0` 的驻留页缺页由软件处理                                         |
| 读 `0x20016000`             | `scause=13`，`stval=0x20016000`，不建立映射，镜像不变                                        |
| 跳转到已映射的 `0x20010000` | `scause=12`，`stval=0x20010000`，没有当作可恢复的读写缺页，镜像不变                          |

如果本机 QEMU 不支持 `svade` CPU 属性，去掉 `--svade` 仍可运行其余三组。复跑第 11、12 章的逐字节回归时，必须先禁用分页演示，避免有意写入的交换数据改变旧测试的镜像预期：

```bash
make -C source BUILD=../build/ch13-disk-only CPUS=3 FS_DEMO=0 PAGING_DEMO=0 all
python3 -I tests/ch11_disk.py build/ch13-disk-only/kernel.elf
make -C source BUILD=../build/ch13-fs-only CPUS=3 FS_DEMO=1 PAGING_DEMO=0 all
python3 -B tests/ch12_fs.py build/ch13-fs-only/kernel.elf
```

### 13.7　用 GDB 验证页表变化及原指令重试

两个终端分别运行：

```bash
make -C source BUILD=../build/ch13 CPUS=3 GDB_PORT=12313 qemu-gdb
gdb-multiarch -q build/ch13/kernel.elf
```

匿名窗口所在的 Sv39 路径经过根表索引 0、次级表索引 256；叶表中第 0、1 页对应索引 16、17。用它们观察页框释放之前和换入之后的 PTE。最后一次 `finish` 仍停在 S 态，先在这里检查内核可见的页表；进 U 态后只比较 PC。

```gdb
set logging file evidence/ch13/gdb-paging.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12313
hbreak *swap_write
continue
p/x $scause
p/x $stval
p/d $a0
x/2gx $a1
set $victim = $a1
set $root = 'user.c'::current->space->root
set $l1 = (unsigned long *)(($root[0] >> 10) << 12)
set $l0 = (unsigned long *)(($l1[256] >> 10) << 12)
p/x $l0[16]
hbreak *page_free if $a0 == $victim
continue
p/x $l0[16]
disable 2
continue
p/x $stval
p/d $a0
x/2gx $a1
p/x $l0[17]
disable 1
hbreak *swap_read
continue
p/x $stval
p/d $a0
set $dest = $a1
set $retry = $sepc
x/2gx $dest
finish
x/2gx $dest
disable 3
finish
p/x $l0[16]
hbreak *$retry
continue
p/x $pc
p/x $retry
detach
set logging enabled off
quit
```

实测第一次换出是因读取 `0x20013000`，牺牲页第一个字为 `0x0000000100000001`，即第 0 页；进入 `page_free()` 时它的 PTE 已是 0。第二次换出的第一个字为 `0x0000000300000001`，证明绕过了再次访问的第 1 页。随后 `swap_read(0, ...)` 把清零的新缓冲区恢复为第 0 页的图样，PTE 重新有效。最后 U 态 PC 与记录下的 `sepc` 同为 `0x20000104`，说明没有跳过缺页的 `ld`。脱离 GDB 后等线程回收，再退出 QEMU。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。

