# 17 · 两种驻留预算的可重复基准

[课程目录](../README.zh-CN.md) · [English](README.md)

> **参考快照：** [`d0c5df1`](https://github.com/qlAD/cortex-sigma/tree/d0c5df1638b4270727c3da2d87eea1c761b1654a)。独立复跑时，从参考仓库根目录执行下列命令；`$run` 存放本课产物。后面的代码路径均相对于本课源码根目录。

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-17-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d0c5df1638b4270727c3da2d87eea1c761b1654a && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**顺做：** 留在你自己的仓库，从第 16 课的结果（参考 `d4067bd`）继续，不执行上面的 `worktree add`。将 `ref` 设为参考仓库的绝对路径，用 `run=$(mktemp -d)` 保存新产物。先做实现步骤；需要核对或补齐时，使用[本课参考补丁的用法](../README.zh-CN.md#reference-patches)。下面的实验命令均在正在验收的源码根目录运行。

## 问题：换出少了，就一定更快吗？

固定六页负载与磁盘夹具，只把驻留预算从三改为五。先预测六页都写过、尚未回收时驻留峰值和 `out - in`。耗时还受模拟器和宿主影响，把它作为另一项观测，不作为正确性断言。

## 实现受控对照

1. 在 `source/Makefile` 暴露 `ANON_LIMIT` 并一致传给分页器与演示。把验证标记改成完整的内核日志行，不让宿主从诊断交错的用户字符猜结果。报告预算、零页、换入/换出、峰值和相关计数，保留清理检查。
2. `benchmarks/ch17_paging.py` 沿用正确性测试的页图样和镜像核验；每次启动重置夹具，每预算预热一次，随后在各轮交替运行顺序。保存两个 ELF 的真实哈希和工具版本；保留所有记录，算时间摘要时排除预热。
3. 从**同一个快照**先跑第 16 课正确性门槛。`ANON_LIMIT` 不同就用不同构建目录。`--runs 1` 得到两个测量样本，可做冒烟，不能声称典型耗时。下列命令为每个预算测十轮。

```bash
bash tests/ch16_demo.sh "$run/regression" && (
  for budget in 3 5; do
    make -C source BUILD="$run/limit-$budget" CPUS=3 FS_DEMO=1 FILE_DEMO=0 \
      PAGING_DEMO=1 SHELL_DEMO=0 PAGING_FAULT_TEST=0 ANON_LIMIT="$budget" all || exit 1
  done
  python3 -B benchmarks/ch17_paging.py "$run/limit-3/kernel.elf" \
    "$run/limit-5/kernel.elf" --out "$run/benchmark" --runs 10
)
```

检查 `summary.log` 和 `samples.csv`。正式轮数下 CSV 有 22 行数据：两行预热、每预算十行测量。两种构建都恢复页图样并清理。报告时 `peak=budget`、`out-in=6-budget`。参考对照观察到预算大的一组换出更少，那是该工作负载的观测，不是通用性能保证。

**练习：** 按测量行逐项算计数平衡，再比较排除预热后的耗时范围。若范围重叠就如实写出；不能只以中位数宣称加速。预算不对或标记缺失先查旧对象和测试快照。图样、镜像检查不通过时先修正确性，不解释时间。

在你当前的源码树上运行参考判定器；GDB、现场输入或作业需按上文另做：

```bash
python3 "$ref/scripts/learn.py" verify 17 --tree "$PWD"
```

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch17>) · [上一课 16](../16-integration/README.zh-CN.md) · [下一课 18](../18-release/README.zh-CN.md)
