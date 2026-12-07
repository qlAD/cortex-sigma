# 14 · 从 U 态访问文件的 ABI

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`6181341`](https://github.com/qlAD/cortex-sigma/tree/618134190c82054707dcfae88bbbb62856391424)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-14-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 618134190c82054707dcfae88bbbb62856391424 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 13 课的结果（参考 `f9b9b26`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：内核为什么不能把用户指针当普通 C 指针？

系统调用同时跨两处边界：文件权限依赖内核持有的身份，地址权限依赖调用者的地址空间。FD 合法也不代表用户缓冲区安全。先预测：如果把文件读到用户代码页，文件偏移应当前进吗？

## 实现步骤

1. 扩展 `source/abi/syscall.h`，保留 1–5：`OPEN=6`、`READ=7`、`WRITE=8`、`CLOSE=9`。内核保存 UID 和四个描述符（3–6）；打开时将有长度上限的文件名复制到内核，记许可模式和位置，拒绝未打开或模式不符的 FD。`OPEN` 只打开现有文件，本课文件由内核夹具准备。
2. `source/mm/vm.c` 检查范围溢出和涉及的每一页，要求规范的用户 VA，检查 U 和所需的读写权限。逐页复制，允许适用的匿名页按需分配或换入。早先翻译的页可能在处理后一页时已经换出，不能把整段虚拟缓冲区当成一个连续物理区。
3. `source/kernel/file_syscall.c` 使用有上限的内核中转缓冲。`READ` 先查目标范围、取字节、复制到用户，成功后才按实际字节数推进偏移。`WRITE` 先完整复制入内核再替换文件内容，拒绝的输入不能写文件。用 `table->uid` 检查权限，不相信用户传的身份。本 ABI 的 `WRITE` 替换文件并重置句柄偏移，不是 POSIX 追加或 `lseek`。
4. 嵌入 `source/user/file_test.c` 验证所有者/访客、坏 FD、坏缓冲区和跨页名称、EOF，以及 32 字节 `roundtrip.bin`。退出收回句柄；做交换缓冲和固定页两个构建。

```bash
make -C source BUILD="$run/pageable" CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=1 all
make -C source BUILD="$run/pinned" CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=0 all
python3 -B tests/ch14_files.py "$run/pageable/kernel.elf" --pinned-kernel "$run/pinned/kernel.elf"
```

预期 `[host] ch14 file syscall regression passed`。两个用户现场均以 0 退出，再次启动读到准确的 `roundtrip.bin`，其他文件区字节不变。分页版产生额外换入；固定页版不改交换区。**练习：** 找出 `file_read` 的目标检查和成功时的偏移更新；在 `file_test.c` 定位拒绝复制后不会吞掉下一段数据的用例，区分 `EFAULT`（内存）与 `EACCES`（文件权限）。若来宾 panic 而非返回 ABI 错误，先定位绕过用户范围检查的路径。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 14 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch14>) · [上一课 13](../13-swap/README.zh-CN.md) · [下一课 15](../15-disk-elf/README.zh-CN.md)
