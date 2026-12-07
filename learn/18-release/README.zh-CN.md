# 18 · 离线演练发布与热修

[课程目录](../README.zh-CN.md) · [English](README.md)

## 问题：发布标签应该指向哪里？

分支会前进；发布标签命名一个审阅过的集成点。如果切出 release 后开发仍在继续，把标签打到当前 `develop` 会意外发布下一周期的内容。先预测首发、修复版和修正都回合后的 `develop` 分别能追溯哪些提交。

## 在一次性仓库搭出提交关系

1. 建立纯本地仓库的 `main`、`develop`。从 `develop` 的功能候选切出 `release/practice`；在 `develop` 补一个下周期提交，在 release 补另一个修正。不需要远端。
2. 把 release 用 `--no-ff` 合入 `main`，使集成点显式存在。在合并提交打附注标签 `practice-v1.0.0`。发布修正另回合 `develop`。
3. 从该标签切 `hotfix/practice`、补一次修复，再 `--no-ff` 合入 `main`；给第二个合并点打 `practice-v1.0.1`，并把修复回合 `develop`。[`scripts/release-practice.sh`](../../scripts/release-practice.sh) 提供完整命令、隔离的提交身份和判断条件。
4. 先验证父提交与祖先关系，再清理练习分支。这里没有真实发布，不能在项目本身的 `main`、远端或标签上做这些操作。

从参考仓库运行下面的练习并检查结果。它建立新的仓库，不继承工作区的钩子、签名、远端或凭据。

```bash
out=$(mktemp -d)
bash scripts/release-practice.sh "$out"
practice=("$out"/release-practice-*)
practice=${practice[0]}
git -C "$practice" cat-file -t refs/tags/practice-v1.0.0
git -C "$practice" rev-list --parents -n 1 'practice-v1.0.0^{commit}'
git -C "$practice" rev-list --parents -n 1 'practice-v1.0.1^{commit}'
git -C "$practice" ls-tree --name-only 'practice-v1.0.0^{commit}'
git -C "$practice" ls-tree --name-only develop
```

应有 `[learn] release and hotfix rehearsal passed`、两个标签对象，两个被标记的合并提交均有两个父提交。`main` 位于第二个标签，两个修复都进入 `develop`；`next.txt` 只在 `develop`，未随首发进入。`git -C "$practice" remote -v` 应为空。

**练习：** 先不看脚本最后的断言，自己用 `rev-parse` 与 `merge-base --is-ancestor` 找两个合并点的父提交，证明热修从首发而非晚于首发的开发版本切出。标记只有一个父提交或错带下周期内容时，查 `--no-ff`、起点分支和打标签的时机。正式发布还需通过[项目发布门槛](../../docs/launch-checklist.md)，并在干净候选上重新验证。

[橙皮书深读（可选）](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch18>) · [上一课 17](../17-benchmark/README.zh-CN.md) · [下一课 19](../19-architecture/README.zh-CN.md)
