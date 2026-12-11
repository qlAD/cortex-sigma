<a id="lab-ch16"></a>

## 第 16 章　八项能力的综合演示

> **动手入口：** [本章源码](../../../course/lessons/16-integration) · [手动验收](#verify-ch16) · 自动验收 `python3 -m tools.course verify 16`。先想一想：手上的证据究竟能证明什么？

本章从第十五章合入后的工程重新构建，复跑磁盘、文件系统、换页、文件 ABI 和 Shell 五组回归，再用 GDB 核对三核计数与用户态抢占。早期章节的记录用来解释实现演进，本轮通过与否以新生成的日志为准。

### 16.1　准备演示与证据

| 能力 | 本轮验收判据 | 本轮记录 | 历史或补充证据 |
| --- | --- | --- | --- |
| 进程与线程 | 两个用户线程退出并回收共享地址空间；Shell 在两个独立运行中从磁盘加载 U 态程序并返回提示符 | `fs.log`、`shell.log` | [第 7 章 GDB](../../../evidence/ch07/gdb-switch.log)证明两个进程用不同 `satp` 访问相同的栈 VA；[第 8 章 GDB](../../../evidence/ch08/gdb-threads.log)证明线程共享 `satp`。本轮不重跑这两种早期构建 |
| 处理机调度 | 时钟中断进入 `user_preempt`，传入的恢复 PC 与 `sepc` 相同 | 手工 `gdb.log` | [第 9 章的单核与三核对照](../../../evidence/ch09) |
| 同步与互斥 | 原子计数和锁保护计数均为 6,000，B 阻塞后接手 A 的锁并读取 42 | `fs.log`、手工 `gdb.log` | [第 10 章记录了锁持有者与等待状态](../../../evidence/ch10/gdb-sync.log) |
| 虚拟内存与页面置换 | 匿名页换出后重新读回，页数据与磁盘记录吻合，退出时页框和交换槽归还 | `paging.log` | [第 13 章 Svade 对照](../../../evidence/ch13/paging-regression.log)，默认综合脚本不运行 |
| 文件系统 | 读写经过真实 virtio-blk，重启后目录、inode 与文件内容保持一致 | `disk.log`、`fs.log` | — |
| 系统调用 | U 态通过文件调用写入并回读 32 字节，宿主核对实际文件内容 | `file-abi.log` | — |
| 权限与安全 | 窗口越界读、匿名页取指、访客访问私有文件和非法用户缓冲区均被拒绝 | `paging.log`、`file-abi.log`、`shell.log` | — |
| Linux 工具链与调试 | 独立构建 RV64 内核、核对用户 ELF 的 LOAD 段，用 GDB 观察三核和陷阱现场 | `manifest.log`、`app-elf.log`、手工 `gdb.log` | — |

演示先展示启动、同步与抢占，再展示换页和文件权限，最后从 Shell 启动磁盘应用。几组用例的编译开关不同，每种配置使用独立的内核和磁盘。**`summary.log` 的通过只表示五组宿主回归通过**，不代表 GDB、现场 Shell 或可选 Svade 对照已采集；这些结果要看各自日志。

### 16.2　串联五组 QEMU 宿主回归

参考 [本章 `tests/ch16_demo.sh`](../../../course/lessons/16-integration/tests/ch16_demo.sh)：从新建日志目录建立隔离构建，每个场景独立产生镜像，失败时停止并保留失败日志。清单记录路径、工具和开关；如果源码在 Git 中跟踪，也记录版本与改动。独立源码包同样能执行回归。

<a id="verify-ch16"></a>

**动手练习：** 选三项主张（例如所有 hart 进入 S 态、页内容经换出仍一致、访客不能读私有文件），逐一标出哪份日志的哪一行，或哪个宿主不变量，支持它。汇总漏掉的用例不能算通过，应顺着失败用例找构建和串口日志。

从工程根目录运行。`mktemp` 为本轮分配新目录，脚本最后打印 `evidence: 绝对路径`，保留这个路径供 GDB、现场演示和归档使用。不要使用书中已归档的 `evidence/ch16/run01`：其中的 `workdir` 是原机器的构建路径。

```bash
mkdir -p evidence/ch16 &&
  run_root=$(mktemp -d "$PWD/evidence/ch16/run-XXXXXX") &&
  run_dir="$run_root/logs" &&
  bash tests/ch16_demo.sh "$run_dir"
```

各回归脚本在自己的临时镜像中运行。磁盘和文件系统场景会重启同一临时镜像，分页场景另外检查越界和 NX，文件 ABI 场景同时检查分页与固定页两种构建。Shell 场景连续两次运行 `hello.elf`，并覆盖权限拒绝和 ELF 格式错误。

`manifest.log` 记录源码目录、构建开关、工具版本和产物哈希；有 Git 跟踪记录时也保存版本及工作区状态。`workdir` 只用于寻找**本轮、当前机器**的 ELF。若要发布可复核的验收，先提交源码和脚本，再在干净的检出中重跑。

若本机支持 Svade，可以额外复跑分页用例并留一份单独的日志；这不是五组回归通过的必要条件：

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
set -o pipefail
python3 -B tests/ch13_paging.py "$work/paging/kernel.elf" \
  "$work/guard/kernel.elf" "$work/nx/kernel.elf" --svade \
  2>&1 | tee "$run_dir/paging-svade.log"
```

### 16.3　为本轮镜像补录 GDB

两个终端都进入工程根目录，不要切换提交或修改源码。**终端一**继续使用上一步的 `run_dir`；若换了终端，先把 `run_dir` 设为脚本刚打印的证据路径。启动本轮文件系统构建。它具有第十章的同步演示，也保留定时器抢占。

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
test -f "$work/fs/kernel.elf" &&
  make -C source BUILD="$work/fs" CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 \
    GDB_PORT=12316 qemu-gdb
```

**终端二**输入相同的证据路径，加载同一个内核 ELF。`-cd` 让 GDB 把相对日志路径写在本轮目录内：

```bash
read -r -p '粘贴本轮 evidence: 后的绝对路径: ' run_dir
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
test -f "$work/fs/kernel.elf" &&
  gdb-multiarch -q -cd="$run_dir" "$work/fs/kernel.elf"
```

如果找不到 ELF，先核对是否误用了历史 `manifest.log`；若本轮 `build/` 已清理，回到第 16.2 节重新生成本轮构建和日志。然后在 GDB 输入：

```gdb
set logging file gdb.log
set logging overwrite on
set logging enabled on
target remote 127.0.0.1:12316
info threads
hbreak *user_run
continue
p atomic_counter
p protected_counter
disable 1
hbreak *user_preempt
continue
p/x $scause
p/x $sepc
p/x $a1
detach
set logging enabled off
quit
```

GDB 应枚举三个 CPU，两个计数器均为 6,000。进入 `user_preempt` 时，`scause` 应为 `0x8000000000000005`，`sepc` 与 `a1` 应相同。脱离 GDB 后等线程退出并回收地址空间，再在终端一按 **Ctrl+A**、**X** 退出 QEMU。

### 16.4　现场演示一次磁盘启动路径

继续在工程根目录使用同一个 `run_dir`。为现场演示单独创建镜像，并把串口会话保存在本轮日志目录。脚本的 `shell.log` 不替代这份交互记录。

```bash
work=$(sed -n 's/^workdir=//p' "$run_dir/manifest.log")
set -o pipefail
test -f "$work/shell/shell-app.elf" &&
  image_dir=$(mktemp -d "$work/shell/interactive-XXXXXX") &&
  python3 -B tests/ch15_shell.py "$work/shell/shell-app.elf" \
    --image "$image_dir/disk.img" &&
  make -C source BUILD="$work/shell" DISK="$image_dir/disk.img" \
    CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 qemu \
    2>&1 | tee "$run_dir/shell-interactive.log"
```

```text
ls
cat readme.txt
run hello.elf
run hello.elf
cat private.txt
run bad.elf
quit
```

查看目录后，先后展示两次磁盘 ELF 从 U 态以 `0x07` 退出，并回到同一个 Shell。再展示私有文件拒绝与坏 ELF 拒绝。最后看到 `[shell] stopped`，按 **Ctrl+A**、**X** 退出。第 16.2 节的 `shell.log` 保存了同类场景的逐条文本记录。

本章脚本已在 QEMU 10.2.1 上实跑。八种构建配置和五组宿主回归均通过。GDB 看到三个 CPU，两组计数均为 6,000，并捕获到 `scause=0x8000000000000005` 的用户态抢占，传入 PC 与 `sepc` 一致。

验收通过后，顺做读者可以在自己的仓库提交本章改动；跳章读者只需保留本轮输出。
综合验收请保留本轮 `summary.log`，分别核对 GDB 与交互日志；没有跑 Svade 时标明未复测。

