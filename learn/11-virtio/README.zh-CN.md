# 11 · Virtio 块设备与交换槽

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`5da84dc`](https://github.com/qlAD/cortex-sigma/tree/5da84dc9ac07a39b64f2b5104a546170dcaba078)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-11-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 5da84dc9ac07a39b64f2b5104a546170dcaba078 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 10 课的结果（参考 `4141a7e`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：怎样证明字节到过磁盘，而不只在内存缓冲区里？

Virtio 让内核和虚拟设备共享描述符环。本课用现代 MMIO 块设备并轮询完成；要证明持久化，必须重启时使用**同一个镜像**，再由宿主读取字节。先算一算写首末合法交换槽时应变动哪些扇区。

## 实现步骤

1. 在 `source/drivers/virtio_blk.c` 找到块设备 MMIO，完成状态与特性握手（包括现代接口的 `VERSION_1`），设置描述符、available、used 三部分。描述符链由请求头、数据缓冲区、设备写状态字节组成；可写标志站在**设备**视角设置。
2. 描述符可见后发布 available 索引，屏障后通知设备；有期限地等 used 索引，核对完成与状态后才读结果。本课串行化请求，不是并发队列引擎。
3. `source/abi/disk_layout.h` 以 512 字节扇区划界：扇区 0 给 scratch，`[1,12288)` 给文件系统，`[12288,16384)` 给交换区。`source/mm/swap.c` 每个 4 KiB 页映射八扇区，检查容量和槽边界。8 MiB 镜像只允许 512 个槽（0–511），设备更大也不扩张教学布局。
4. `source/kernel/disk_test.c` 写入已知图样并读回；用同镜像重启，区分首启和重启路径。宿主检查真实磁盘字节，还测试无盘、太小的盘以及大盘的槽边界。

```bash
make -C source BUILD="$run/disk" CPUS=3 all
python3 -B tests/ch11_disk.py "$run/disk/kernel.elf"
```

通过标志是 `[host] ch11 disk regression passed`，且受保护字节不动。**练习：** 计算第 511 槽的首末扇区，解释即使硬盘容量还有余量，为什么也拒绝第 512 槽。找不到合适设备时查 `virtio-mmio.force-legacy=false`；队列卡住时查描述符方向、地址单位、发布与通知顺序。绝不指向真实磁盘。验证器使用自己临时镜像，不接触 Make 自动创建的那张盘。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 11 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch11>) · [上一课 10](../10-locks/README.zh-CN.md) · [下一课 12](../12-filesystem/README.zh-CN.md)
