# 16 · 把机制合在一起验收

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`d4067bd`](https://github.com/qlAD/cortex-sigma/tree/d4067bdf30e4a90452af29552a776ccee74998a4)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-16-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d4067bdf30e4a90452af29552a776ccee74998a4 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 15 课的结果（参考 `8fce588`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：手上的证据究竟能证明什么？

综合系统不是一张截图。一个镜像不能演示每种编译期开关；通过串口自检也不能证明没跑过的 GDB 观察。做一套能交代**哪个提交、什么构建、怎么运行、得到什么结果**的证据。

## 组织一次综合验收

1. 读 `tests/ch16_demo.sh`。它用八个独立构建：磁盘、文件系统、分页、越界、NX、文件 ABI、固定页文件 ABI、Shell。宿主脚本分为五个测试组。某组的夹具和预期错误可能不适用于其他组，不能把同一个 `kernel.elf` 发给所有脚本。
2. 运行前查被测源码提交和本地改动。给脚本一个还不存在的日志目录；它保存选项、可执行文件哈希、工具版本、子进程日志和通过标志。清单里的 `gdb-multiarch --version` 只是记录版本，没有运行调试实验。
3. **不改内核**补一个验收用例：自动回归之后手动做一次真实 Shell 命令，另记夹具；再用启动时的同一个 ELF 完成一项 GDB 观察。把这两类观察与自动汇总分开。

```bash
git rev-parse HEAD
git status --short -- source tests
bash tests/ch16_demo.sh "$run/integration"
grep -F 'five QEMU host regressions passed' "$run/integration/summary.log"
```

期待 `[ch16] five QEMU host regressions passed; record GDB separately`。查 `manifest.log`、`shell.log`、`paging.log` 和 `fs.log`；最后一个还包含 SMP、互斥锁移交、地址空间释放。**练习：** 选三项主张（例如所有 hart 进入 S 态、页内容经换出仍一致、访客不能读私有文件），逐一标出哪份日志的哪一行，或哪个宿主不变量，支持它。汇总漏掉的用例不能算通过，应顺着失败用例找构建和串口日志。

抢占打断用户态提示时，归档分页判定器可能报缺少 `all anonymous words verified after paging`。对固定快照，用 `python3 "$ref/scripts/learn.py" verify 16` 复跑整套测试；它依赖内核记录的线程退出状态，不要求那行提示连续。`compatibility.log` 说明宿主判定器的临时改动，集成 `manifest.log` 也会记录运行时该测试文件有改动。带 `--tree` 则原样运行你自己工作树中的测试套件。

现场检查也在本课源码树构建 Shell 与夹具。在 `cortex>` 输入 `run hello.elf` 并另记 `0x07` 退出，再按 **Ctrl+A、x**。

```bash
shell_make() {
  make -C source BUILD="$run/live" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 "$@"
}
shell_make "$run/live/kernel.elf" shell-app &&
  python3 -B tests/ch15_shell.py "$run/live/shell-app.elf" --image "$run/live/shell.img" &&
  shell_make DISK="$run/live/shell.img" qemu
```

独立 GDB 证据可以用 `make -C source CPUS=3 FILE_DEMO=0 PAGING_DEMO=0 BUILD="$run/debug" qemu-gdb` 启动，另开 `gdb-multiarch -q "$run/debug/kernel.elf"`。输入 `target remote 127.0.0.1:1234`、`info threads`，应有三个虚拟 CPU。执行 `detach`、`quit` 后退出 QEMU。这只证明有三个 CPU，不证明发生了时钟抢占；验证抢占看[第 09 课](../09-preemption/README.zh-CN.md)。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 16 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch16>) · [上一课 15](../15-disk-elf/README.zh-CN.md) · [下一课 17](../17-benchmark/README.zh-CN.md)
