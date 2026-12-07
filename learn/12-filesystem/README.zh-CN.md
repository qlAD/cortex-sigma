# 12 · CortexFS 与重启持久化

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`56fa5fd`](https://github.com/qlAD/cortex-sigma/tree/56fa5fd2c07ffa05610042128424c7157e866f52)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-12-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 56fa5fd2c07ffa05610042128424c7157e866f52 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 11 课的结果（参考 `5da84dc`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：文件名可用之前，磁盘需要先有什么？

把名称到 inode 的映射与元数据、数据分开。根目录项指向 inode；inode 保存长度、所有者、模式和数据区间。先预测两者的文件名都可见时，非所有者对 `0600` 和 `0644` 分别能做什么。

## 实现步骤

1. `source/fs/fs.c` 以第 11 课分出的文件区起点为相对块号：块 0 超级块、1 inode 表、2 根目录、3 起固定数据区间。格式保持小：一个根目录、文件最多 32 KiB、无日志。相对偏移转成磁盘扇区前先判范围。
2. `fs_mount` 在超级块为空时格式化，先初始化表块再写超级块；已有盘则验证布局、inode 范围和模式、目录引用。遇到非空的坏元数据应拒绝，不能擅自重新格式化覆盖。
3. 把 `lookup`/`fs_stat` 和数据访问分开。`fs_create` 写 inode 和目录项，`fs_read` 按 EOF 截断并处理跨块，`fs_write` 写定长数据区并更新长度。`can_access` 按身份选择 owner/other 权限位，检查读写；不是完整 Unix 的 UID/GID 和目录权限模型。
4. 在 `source/kernel/fs_test.c` 检验公开/私有文件，再用宿主测试首启和同镜像重启，检查指定文件和镜像保护区。坏元数据仅注入测试用的独立镜像。

```bash
make -C source BUILD="$run/fs" CPUS=3 FS_DEMO=1 all
python3 -B tests/ch12_fs.py "$run/fs/kernel.elf"
```

看到 `[host] ch12 filesystem regression passed`、首启格式化与后续挂载，以及跨块、EOF、拒绝坏元数据且不覆盘。**练习：** 跟踪测试镜像里的一个目录项和 inode，找到它的数据区；解释为什么 `lookup` 成功不代表有读权限。若第二轮仍格式化，先查镜像是否被重置或落盘元数据不被接受。本课验证正常持久化和拒绝路径，不保证任意断电的崩溃一致性。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 12 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch12>) · [上一课 11](../11-virtio/README.zh-CN.md) · [下一课 13](../13-swap/README.zh-CN.md)
