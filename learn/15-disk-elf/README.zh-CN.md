# 15 · Shell 与从磁盘运行 ELF

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`8fce588`](https://github.com/qlAD/cortex-sigma/tree/8fce5888fea38dd5e08eeb78cd8818010f916162)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-15-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 8fce5888fea38dd5e08eeb78cd8818010f916162 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 14 课的结果（参考 `6181341`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：不重新链接内核，怎么运行另一个程序？

这是另一条进入 U 态的路。第 06 课把字节嵌入内核；现在内核从 CortexFS 读可执行文件。先预测替换一个文件会改应用 ELF 和镜像，还是会改内核 ELF。命令循环在 **S 态**，不是 POSIX 用户态 Shell。

## 实现步骤

1. 打开轮询 UART 接收，在 `source/kernel/shell.c` 读有上限的命令行，提供 `ls`、`cat NAME`、`run NAME`、`quit`；目录可见不等于能读文件。`run` 以 Shell 的访客身份工作，不是无约束加载器。
2. `source/kernel/elf_load.c` 先查读权限，再验证静态的小端 RV64 ELF64 可执行文件。本格式仅支持固定教学地址的两个页对齐装载段，一个 RX、一个 RW，各不超过一页。入口必须处于文件实际提供的代码字节内；分配、复制前核对文件和内存范围。文件长度和内存长度之间清零，让 `.bss` 初始为零。
3. 另建 U 态栈，保存内核调用现场后进入程序，沿用 `PUTCHAR`/`EXIT` ABI。用户退出后恢复 Shell、切出用户根页表再释放资源。对不支持或无权读取的文件明确报错，不转入执行。
4. 用 `source/user/disk_app.S` 和 `disk_app.ld` 构建程序，检查初始化字 `42` 和一个本应为零的字。沿用宿主镜像写入器，将 `shell-app.elf` 装为盘上的 `hello.elf`。

```bash
shell_make() {
  make -C source BUILD="$run/shell" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 "$@"
}
shell_make "$run/shell/kernel.elf" shell-app
riscv64-linux-gnu-readelf -h -lW "$run/shell/shell-app.elf"
python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --kernel "$run/shell/kernel.elf"
sha256sum "$run/shell/kernel.elf" >"$run/kernel-before.sha256"
```

自动测试检查列表、权限拒绝、坏文件和缺失文件、两次 `0x07` 退出且镜像字节不变。亲手体验时运行下一段，在 `cortex>` 输入 `ls`、`cat readme.txt`、`cat private.txt`、`run bad.elf`，最后两次 `run hello.elf`。前两种异常有错误消息；正常运行显示 `[shell] loaded from disk: hello.elf`、`[disk-app] data and bss OK`、`[shell] exit=0x07` 并回到提示符。`quit` 只结束来宾 Shell，**Ctrl+A、x** 才退出 QEMU。

```bash
python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --image "$run/original.img" &&
  shell_make DISK="$run/original.img" qemu
```

## 只替换应用

在这个独立源码树编辑 `source/user/disk_app.S`，在原有消息串内追加 `[disk-app] built in lesson 15\n`，保留原 `data and bss OK\n`。对照 `readelf -lW` 的两项 `LOAD`；可写段的内存长度大于文件长度，因为 `.bss` 不占文件内容。只重建 `shell-app`，检查之前的内核哈希，用**另一张**新镜像再运行 `hello.elf`，检查新消息和退出 `0x07`。

```bash
shell_make shell-app && sha256sum -c "$run/kernel-before.sha256" &&
  python3 -B tests/ch15_shell.py "$run/shell/shell-app.elf" --image "$run/changed.img" &&
  shell_make DISK="$run/changed.img" qemu
```

若没有新消息，检查传给 `DISK` 的路径。若出现 `invalid ELF`，先查段地址、大小和标志；加载器并不支持任意 Linux ELF。宿主写入器遇到已存在的镜像会拒绝而不是覆盖。[仓库首页的快速启动](../../README.zh-CN.md)运行当前版；本实验固定使用当课快照。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 15 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch15>) · [上一课 14](../14-file-abi/README.zh-CN.md) · [下一课 16](../16-integration/README.zh-CN.md)
