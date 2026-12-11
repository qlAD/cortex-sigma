# 第六篇　发布与架构取舍

<a id="lab-ch18"></a>

## 第 18 章　用 Gitflow 发布与修复版本

**本章是发布演练，不是发布公告。** 练习使用新建的纯本地仓库，不改 Cortex-Σ 的分支、标签或远端。实际发布仅在团队批准且验收完成时进行。原始项目已有 `v1.0.0`，不要移动该标签。

<a id="verify-ch18"></a>

### 先在离线仓库验收

> **动手入口：** [演练脚本](../../../scripts/release-practice.sh) · [检查标签与回合](#verify-ch18) · 自动验收 `python3 -m tools.course verify 18`。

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

**练习：** 先不看脚本最后的断言，自己用 `rev-parse` 与 `merge-base --is-ancestor` 找两个合并点的父提交，证明热修从首发而非晚于首发的开发版本切出。标记只有一个父提交或错带下周期内容时，查 `--no-ff`、起点分支和打标签的时机。正式发布还需通过[项目发布门槛](../../../docs/release-checklist.md)，并在干净候选上重新验证。

以下 18.1–18.3 是实际项目的 [Gitflow](https://nvie.com/posts/a-successful-git-branching-model/) 流程参考，**不是课程验收所需命令**。没有对外发布计划时，到离线验收通过即可停。

### 18.1　创建发布分支

用干净检出的回归清单确认已验收提交的 SHA。若 `develop` 已前进，不要从未经验证的新 HEAD 切发版分支。以下命令确认所选 commit 在 `develop` 历史上，再从这个 commit 切出分支：

```bash
git switch develop &&
  git pull --ff-only origin develop &&
  read -r -p '粘贴已验收提交的 SHA: ' tested_commit &&
  git merge-base --is-ancestor "$tested_commit" HEAD &&
  git switch -c release/1.0.0 "$tested_commit" &&
  git push -u origin release/1.0.0
```

若在 `release/1.0.0` 提交了发布修正，必须在新提交上重跑最终版回归与适用的基准，记录该候选版本的源码 SHA、开关、产物哈希和结果；不要沿用切分支前的通过记录。

### 18.2　合入 main、打标签并回合 develop

1. 从 `release/1.0.0` 向 `main` 开 PR。审阅通过后用 **Create a merge commit** 合并，先保留发布分支。
2. 从已合并的 PR 页面复制合并提交 SHA，运行下方命令，在这次发布的合并提交上创建并推送附注标签。
3. 如果发布分支在切出后有新增提交，从同一个 `release/1.0.0` 向 `develop` 开 PR，用 **Create a merge commit** 带回发布修正。如果发布分支的提交已经包含在 `develop`，可直接确认回合完成。若回合有冲突，从最新 `develop` 创建临时同步分支，在该分支合入发布分支并解决冲突，再开 PR 回合 `develop`。
4. 确认版本标签已推送且发布修正已回合，再删除发布分支。GitHub 发布说明和产物关联到已推送的 `v1.0.0` 标签。

```bash
git fetch origin
read -r -p '粘贴 release PR 的合并提交 SHA: ' release_commit
git merge-base --is-ancestor "$release_commit" origin/main &&
  git tag -a v1.0.0 "$release_commit" -m "Release v1.0.0" &&
  git push origin refs/tags/v1.0.0
```

### 18.3　紧急修复已发布版本

```bash
git switch main
git pull --ff-only origin main
git switch -c hotfix/1.0.1
```

完成修复和回归后推送分支，用 **Create a merge commit** 合入 `main`，在该 PR 的合并提交上打 `v1.0.1` 标签。将同一修复回合 `develop`。如果已有正在准备的 `release/*` 分支，则将修复回合该发布分支，由该版本的发布回合带入 `develop`。确认修复已进入所需分支后，再删除临时分支。

| 验收项         | 检查方法                                                                                                                |
| -------------- | ----------------------------------------------------------------------------------------------------------------------- |
| 版本可定位     | `git show --no-patch v1.0.0` 可查看标签及对应的发布合并提交                                                           |
| 修正已回合     | 确认发布分支提交已包含在 `develop`，有回合 PR 时核对其合并记录。紧急修复如先回合发布分支，核对对应的 `release/*` PR |
| 临时分支已清理 | 标签推送且回合完成后，在 GitHub 分支列表检查                                                                            |

