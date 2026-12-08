# 贡献与反馈

## 报告复现问题

先说明入口：**橙皮书参考章**、**自己的实现**，还是**根目录快速体验**。它们可能使用不同的 Makefile 和通过标记。

1. 查[橙皮书](<Cortex-Σ 从零到一橙皮书.md#chapter-index>)和[复现指南](docs/reproducibility.md)，用新的构建目录和一次性镜像重试。
2. 提供章号、项目版本（有 Git 时附 `git rev-parse HEAD`）、宿主/WSL、QEMU 和交叉 GCC 版本、确切命令、预期与实际结果。说明是否改过源码；附最小的相关日志。
3. 删除凭据、隐私路径和个人信息。不要上传真实磁盘镜像、没有分发权的团队报告或证据。仓库公开不等于授权再分发，参见[许可说明](docs/third-party-notices.md)。

## 修改课程

直接编辑 `learn/NN-*/` 的源码或测试。只有步骤、输出、解释或验收标准变更时，才同时改橙皮书对应章节。一般修正不改 `course.json`，也不为章节写 README。

```bash
python3 tests/check_learning_docs.py
python3 scripts/learn.py verify 05       # 检查刚编辑的第 5 章
python3 scripts/learn.py patch 05        # 查看第 4→5 章的教学差异
```

`patch 05` **不是**这一次修复的差异。如果后续课也有同一个 bug，用 `propagate` 只同步本次修复。它以本地 `HEAD` 为修前基准，读取源章当前工作区（含未暂存改动）；把有关路径用 `--path` 限定住，不要把其他未提交的改动带过去。已提交修复时，用 `--base` 指定包含源章目录、尚未修复的提交，不需要远程历史。

```bash
# 先预览；只选择确实需要相同修复的后续章。
python3 scripts/learn.py propagate 05 --to 06 08 --path source/mm/vm.c
# 审阅预览后应用：只更新能干净合并的章节，保留目标章其他改动。
python3 scripts/learn.py propagate 05 --to 06 08 --path source/mm/vm.c --apply
python3 scripts/learn.py verify 06
python3 scripts/learn.py verify 08
```

默认只预览。章内如有冲突，该章保持原样，脚本列出路径并返回非零；显式使用 `--apply` 时，其他无冲突章仍可更新。检查合并后的源码和 `git diff`：文本合并成功不代表行为正确。只改本章的教学或测试时不必同步后续章。`verify NN --tree /path/to/learner` 验收的是读者自己的实现，不会碰参考源码。

修改根目录的完成版要另跑 `bash scripts/quickstart.sh --check` 和[当前回归](docs/reproducibility.md#current-tree--当前源码)，章节验收不能替代它。CI 另检查动态教学差异能从空骨架逐章应用、以及 19 章的自动验收；GDB、真实终端和架构练习依然需要人工观察。
