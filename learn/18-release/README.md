# 18 · Release and hotfix rehearsal

[Course](../README.md) · [简体中文](README.zh-CN.md)

## Question: where should a release tag point?

A branch moves; a release tag names a reviewed integration point. If development continued after you cut a release branch, tagging the current `develop` tip would unintentionally release future work. Predict which commits should be reachable from the first release, from the hotfix release, and from `develop` when both fixes have returned.

## Build the release graph in a disposable repository

1. Create a local repository with `main` and `develop`. From a feature candidate on `develop`, cut `release/practice`. Add one next-cycle commit to `develop` and a different correction to the release branch. No remote is needed.
2. Merge the release into `main` with `--no-ff` so the integration point is explicit. Name that commit with an annotated `practice-v1.0.0` tag. Merge the release correction into `develop` separately.
3. Branch `hotfix/practice` from that tagged commit, make a fix, and merge it into `main` with `--no-ff`. Place `practice-v1.0.1` on that second merge; also merge the fix back to `develop`. The exact commands, safe isolated identity and invariants are in [`scripts/release-practice.sh`](../../scripts/release-practice.sh).
4. Check parent and ancestor relationships before deleting just the temporary practice branches. This is not a real project release. Never run these exercises against your source repo's `main`, remote, or tags.

From the reference checkout, create and inspect that graph. The lab command starts a fresh repository with no hooks, signatures, remote, or credentials inherited from your workspace.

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

Expect `[learn] release and hotfix rehearsal passed`, two tag objects, and two parent IDs for each tagged merge. `main` is at the second tag, both fixes are included in `develop`, and `next.txt` is present only in `develop`, not in the first release. `git -C "$practice" remote -v` should be empty.

**Exercise:** before reading the script's final assertions, use `rev-parse` and `merge-base --is-ancestor` to derive the two merge parents and show that the hotfix was merged from the first release rather than from a later develop commit. If a tagged commit has only one parent or lost track of the next-cycle commit, re-check `--no-ff`, the starting branch, and when you tagged. See the [project release gate](../../docs/launch-checklist.md) for the additional approvals and clean-candidate tests needed for a real publish.

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch18>) · [Previous 17](../17-benchmark/README.md) · [Next 19](../19-architecture/README.md)
