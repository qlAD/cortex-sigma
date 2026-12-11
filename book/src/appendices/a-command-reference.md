<a id="appendix-a"></a>

<a id="appendices"></a>

# 附录 A–E

## A　构建与启动速查

以下命令在 Ubuntu 的仓库根目录执行。每种编译配置使用独立的 `BUILD`。`BUILD=../build/名称` 是相对于 `source/` 的路径，所以产物可从仓库根目录的 `build/名称/` 找到。重跑旧版本时，先确认当前提交已有相应的 Make 参数。

| 场景 | 构建参数 |
| --- | --- |
| 默认内核、文件调用与分页演示 | `CPUS=3`，其他参数取默认值 |
| 第十一章纯磁盘检查 | `CPUS=3 FS_DEMO=0 FILE_DEMO=0 PAGING_DEMO=0` |
| 第十二章文件系统持久化 | `CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0` |
| 第十三章匿名分页 | `CPUS=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1` |
| 第十三章越界读、NX 负例 | 在匿名分页参数基础上分别加 `PAGING_FAULT_TEST=1`、`PAGING_FAULT_TEST=2` |
| 第十四章固定页文件调用对照 | `CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=0` |
| 第十五章终端与 ELF | `CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0`，按 15.6 节先准备镜像 |
| 第十七章驻留预算对照 | 匿名分页配置下分别加 `ANON_LIMIT=3`、`ANON_LIMIT=5` |

~~~bash
make -C source BUILD=../build/check all
make -C source BUILD=../build/check qemu
~~~

`all` 构建内核并在镜像不存在时创建空白 raw 文件。已有镜像会被复用，适合重启持久性检查。验证首次启动时，另指定新的 `DISK` 路径。QEMU 的终端复用模式可用 **Ctrl+A**、**X** 退出。

