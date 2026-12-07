# 05 · 物理页分配与 Sv39

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`b4b6292`](https://github.com/qlAD/cortex-sigma/tree/b4b6292a34843ebd86d27842da2ea54d068aabad)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-05-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" b4b6292a34843ebd86d27842da2ea54d068aabad && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 04 课的结果（参考 `2fa5476`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：不同地址能指向同一份字节吗？

物理页是存储空间；虚拟地址是页表解释的名字。先预测：从别名写入后，从同一页的恒等地址读出时会变吗？

## 实现步骤

1. `source/mm/page.c` 从链接后的内核区域之后建立空闲链表，粒度是 4 KiB 对齐页。分配时摘下一个空闲页并清零。先写入、释放、重新分配，再检查页复用和清零。
2. `source/mm/vm.c` 用每级 9 位 VPN 索引走三级树。有效的中间项不设 R/W/X；缺表就分配一个零页。叶表项把 `PA >> 12` 放到 PPN，按需要设置 V、R/W/X 和 A/D 位。不要映射零地址。
3. 将内核代码和只读区域与可写数据分开，对 RAM、UART 建恒等映射以维持已有访问，再给一个物理页增加 `0x40000000` 的可写别名。把模式 8（Sv39）和根页表 PPN 写入 `satp`，执行 `sfence.vma`。经别名写、经恒等地址读，再反过来验证。
4. 用单独的 `VM_FAULT_TEST=1` 镜像等虚拟内存上线后故意读取零地址，正常路径不做这个负例。

```bash
make -C source BUILD="$run/sv39" VM_FAULT_TEST=0 qemu
make -C source BUILD="$run/null-fault" VM_FAULT_TEST=1 qemu
```

## 通过信号

正常版打印 `page reuse and zeroing passed`、`Sv39 enabled; alias read/write passed`。负例在探测零地址后报告 `scause=0xd`（读缺页）、`stval=0`，停在预期的 panic。两次都用 **Ctrl+A、x** 退出。**练习：** 改从别名写入的数值和对应的 `KASSERT`（一对 `0x434f5254`），不改页映射，确认两种地址仍观察到同一个新值。若写 `satp` 后串口消失，优先检查正在执行的指令、当前栈和 UART 的映射，能读 RAM 不代表对应地址可以取指。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 05 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch05>) · [上一课 04](../04-traps/README.zh-CN.md) · [下一课 06](../06-user-mode/README.zh-CN.md)
