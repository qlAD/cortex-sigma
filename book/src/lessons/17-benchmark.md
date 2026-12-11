<a id="lab-ch17"></a>

## 第 17 章　自动化回归与性能基准

> **动手入口：** [本章源码](../../../course/lessons/17-benchmark) · [手动验收](#verify-ch17) · 自动验收 `python3 -m tools.course verify 17`。先想一想：换出少了，就一定更快吗？

第十六章把八项能力的验收串成了可重复运行的脚本。本章先用同一脚本做正确性门槛，再固定匿名页访问负载，只改变 Clock 分页器允许驻留的页数。记录每轮真实换入、换出与峰值驻留页数，并测量完整 QEMU 运行的宿主用时。

### 17.1　运行正确性门槛

```bash
mkdir -p benchmarks evidence/ch17
```

顺做路线可以在改动前运行一次基线检查。它只用于区分前一章已有问题和本章引入的问题，结果留在 `build/`，不作为第 17 章正式证据。跳章路线直接到第 17.4 节。

```bash
mkdir -p build &&
  before_dir=$(mktemp -d "$PWD/build/ch17-before-XXXXXX") &&
  bash tests/ch16_demo.sh "$before_dir/regression"
```

正式测量前，必须用新目录重跑五组回归，尤其是磁盘镜像逐字节检查和第十三章的越界、不可执行页负例。若还要复查 GDB 或可选的 Svade 对照，按第十六章单独执行，不算在五组宿主回归内。基准程序也会逐轮调用分页验证器，任何数据错误都会终止本次测量。

### 17.2　让驻留预算可以独立编译

在 `source/mm/vm.h` 中用下面的条件定义替换原来的 `VM_ANON_RESIDENT_LIMIT` 定义：

```c
#ifndef VM_ANON_RESIDENT_LIMIT
#define VM_ANON_RESIDENT_LIMIT 3u
#endif
```

在 `source/Makefile` 的顶部配置区加入 `ANON_LIMIT ?= 3`。在 **`vm.o` 和 `user.o`** 两条编译配方中都加上 `-DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT)`，放在 `-c` 前。前者执行驻留限制，后者打印预算并检查结果，两者必须使用同一个值。原有的静态断言仍约束预算小于六页。

| 项目 | 两组共同设置                                                                           |
| ---- | -------------------------------------------------------------------------------------- |
| 负载 | 第十三章的六个匿名页，每次从相同字节的 CortexFS 镜像启动                               |
| 运行 | 同一台宿主、同一个 QEMU 和工具链、三 hart、128 MiB、`PAGING_DEMO=1`、`FILE_DEMO=0` |
| 变量 | A 组 `ANON_LIMIT=3`，B 组 `ANON_LIMIT=5`                                           |
| 采样 | 每组启动预热一次，再各测十次。奇偶轮交换先后顺序，每次使用新进程与重置后的镜像         |

为两组使用独立构建目录。Make 根据文件时间决定是否重编，复用同一目录并改变参数可能混进旧目标文件。第 17.4 节在提交实现后为每轮新建目录，再按以上设置构建。

### 17.3　复用第十三章的验证器

逐字符输出的用户日志可能因抢占交织。为给回归一个稳定的通过标记，在 `source/kernel/user.c` 的 `finish` 函数开头加入下面的代码。线程 A 只有在分页读回检查成功后才会以状态零退出。内核在退出系统调用中一次输出整行。

```c
#if CORTEX_PAGING_DEMO
    if (current->id == 0 && status == 0) {
        uart_puts("[paging] user data verified\n");
    }
#endif
```

在 `tests/ch13_paging.py` 把原先的用户数据通过标记换成 `[paging] user data verified`，再导入 `time`。把 `verify_paging` 的关键字参数改为 `*, svade=False, budget=3`。在写好本轮镜像后，替换原先调用 `boot` 的一行：

参照 [本章 `benchmarks/ch17_paging.py`](../../../course/lessons/17-benchmark/benchmarks/ch17_paging.py)：它在每轮重建夹具、让两种预算各预热一次，并交替运行顺序。清单记录两个 ELF 的真实哈希和工具版本；时间摘要排除预热，原始 CSV 保留每条记录。`--runs 1` 适合冒烟检查，不能作为典型耗时。

<a id="verify-ch17"></a>

**动手练习：** 按测量行逐项算计数平衡，再比较排除预热后的耗时范围。若范围重叠就如实写出；不能只以中位数宣称加速。预算不对或标记缺失先查旧对象和测试所在的章目录。图样、镜像检查不通过时先修正确性，不解释时间。

在仓库根目录运行下列命令。`run_dir` 每次都不同；宿主回归、两个构建和基准使用同一份章节代码；读取和复跑不需要 Git 历史。若回归失败，不进入基准。命令最后打印证据路径，后续归档使用这个路径。

```bash
mkdir -p evidence/ch17 build &&
  run_dir=$(mktemp -d "$PWD/evidence/ch17/run-XXXXXX") && (
    set -euo pipefail
    bash tests/ch16_demo.sh "$run_dir/regression"

    work=$(mktemp -d "$PWD/build/ch17-XXXXXX")
    for budget in 3 5; do
        make -C source BUILD="$work/limit$budget" CPUS=3 FS_DEMO=1 FILE_DEMO=0 \
          PAGING_DEMO=1 SHELL_DEMO=0 PAGING_FAULT_TEST=0 ANON_LIMIT="$budget" all \
          2>&1 | tee "$run_dir/build-limit$budget.log"
    done
    python3 -B benchmarks/ch17_paging.py "$work/limit3/kernel.elf" \
      "$work/limit5/kernel.elf" --out "$run_dir/bench" --runs 10
    printf 'evidence: %s\n' "$run_dir"
  )
```

`regression/manifest.log` 和 `bench/manifest.log` 应指向同一源码目录；做正式发布取证时在干净检出上运行并保留版本号。`bench/samples.csv` 保留两次预热和二十次正式样本，统计只读 `phase=sample`。如果中途失败，先看对应的构建日志或 `bench/qemu.log` 最后的组别和轮次；缺少 `regression/summary.log` 或 `bench/summary.log` 的目录不能作为完整结果。重跑整个代码块会自动分配新目录，不写入已归档的 `regression01` 或 `bench01`。

### 17.5　解读并归档

[干净检出复跑](../../../evidence/ch17/run02-clean) 在 WSL 2 / QEMU 10.2.1 上使用 `d0c5df1`，先通过五组宿主回归，再完成每组十次正式测量。先查两个清单的提交和产物哈希，再查样本中的 `peak` 分别为 3 和 5，以及每轮的用户数据和镜像检查。该轮 [summary.log](../../../evidence/ch17/run02-clean/bench/summary.log) 的结果如下：

| 驻留预算 | 换入／换出（每次运行） | 宿主全程用时中位数 | 最小–最大 |
| --- | --- | --- | --- |
| 3 页 | 6／9 | 354.884 ms | 349.832–357.859 ms |
| 5 页 | 6／7 | 354.894 ms | 353.475–357.565 ms |

**对这一个负载，增加两页驻留预算让每轮少两次换出，换入仍是六次；没有测出端到端提速。** 宿主用时包括 QEMU 启动、串口和 I/O，两个中位数仅差约 0.01 ms，范围有重叠。十次样本用最近秩计算的 P95 等于当组最大值，不能据此推断长期尾延迟。

早期 [regression01](../../../evidence/ch17/regression01) 与 [bench01](../../../evidence/ch17/bench01) 保留为历史开发记录。它们的清单记录的是第 16 章提交加未提交的第 17 章改动；历史结果同样是换出 9→7、换入不变，两组中位数为 362.280 与 362.201 ms，不作为本轮干净检出的结果。

本轮验证通过后，保留 `$run_dir` 下的两个清单、构建与 QEMU 日志、原始样本和两个总结。发布候选若有新的源码改动，重新取证。

