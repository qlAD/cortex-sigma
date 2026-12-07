# Contributing · 反馈与贡献

Start with a reproducible observation. If a lesson fails, say which path you took: **historical snapshot**, **your own worktree**, or **current quickstart**. These can use different Makefiles and markers.

1. Find the lesson in the [course](learn/README.md), check the [tested tools](docs/reproducibility.md), and retry with a new build directory and fixture. Do not upload a real disk image.
2. Include the lesson and source `git rev-parse HEAD`, host/WSL version, QEMU and cross-GCC versions, exact commands and flags, expected result, and what you actually saw. Add the shortest relevant text excerpt or failing marker; note any local source edits.
3. Remove tokens, private paths, and personal information. Share only the relevant logs that you are authorized to share. Do not share team coursework or evidence on someone else's behalf.

For a local change, keep its scope clear, pair lesson edits across both languages, use `python3 scripts/learn.py verify NN` on historical behavior, and run `bash scripts/quickstart.sh --check` plus the [current regression](docs/reproducibility.md) when changing current behavior. A reference replay alone doesn't test uncommitted source changes; use `verify NN --tree "$PWD"` for your lesson tree. The repository's visibility is not a license grant; see the [authorization note](docs/third-party-notices.md). Discuss proposed externally contributed material with the rights holders before sharing or merging it.

---

反馈从可复现的观察开始。先说明复跑的是**历史快照**、**自己的学习仓库**，还是**当前快速体验**；它们可能使用不同的 Makefile 和标记。

- 查[课程](learn/README.zh-CN.md)与[取证环境](docs/reproducibility.md)，用新的构建目录和一次性镜像重试。不要上传真实磁盘镜像。
- 提供课号、源码 SHA、宿主/WSL、QEMU 与交叉 GCC 版本、准确命令和开关、预期与实际输出、是否有本地改动。优先贴最短日志片段。
- 脱敏令牌、私密路径与个人信息，只分享有权分发的相关材料。不代别人发布团队报告或证据。

本地改动保持范围清晰，双语课页同步；历史效果用 `python3 scripts/learn.py verify NN`，自己的源码树用 `verify NN --tree "$PWD"`。如改当前运行路径，复跑 `bash scripts/quickstart.sh --check` 和[当前回归](docs/reproducibility.md)。公开可见不等于授予许可证，见[授权说明](docs/third-party-notices.md)。外部材料提交和合入前先与权利人确认。
