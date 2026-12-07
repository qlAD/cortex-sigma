# Launch checklist · 公开发布清单

**Draft only / 仅供审阅。** This document does not authorize publishing, change repository settings, grant a license, or announce a release. `v1.0.0` is the prior project release; do not move its tag. 新版课程应在本地验收之后再进入发布流程。

## Before the public update / 公开更新前

- [ ] **Rights:** the project rights holders approve the scope of the source and teaching-document licenses. Review historical patches, logs, and team reports for permission and personal information; identify what stays out of any release. The [third-party notices](third-party-notices.md) alone cannot grant reuse rights. 由权利人确认源码、教程授权及历史材料可分发范围，不代团队选择许可证。
- [ ] **Trial readers:** ask a few people unfamiliar with the project to use one of the two homepages. Give them the candidate only after confirming they may receive it. Record where they stop; fix repeatable blockers before promoting. 经授权邀请没看过项目的人试读，不代替对方填写数据。
- [ ] **Clean candidate:** on the selected SHA record dependencies, run `chain`, `verify --all`, the current `quickstart.sh --check` and `ch16_demo.sh`, and check a real terminal plus at least the intended GDB evidence. Keep new logs separate from old evidence. For timings record every sample and warmup. 在干净候选上重新验证；不要拿历史或未提交时的记录替代。
- [ ] **Release branch and public checks:** use the project's existing Gitflow, merge the reviewed candidate to `main`, confirm the default-branch homepage, full-clone commands, bilingual navigation and actual GitHub Actions run. Bring release corrections back to `develop`. Only then create an approved new tag/Release and update About/topics; leave `v1.0.0` intact. 对外操作需要另外确认，不根据本文件自动执行。
- [ ] **Share a worked lab, not just a repo URL:** use one of the following drafts after verification. Point to the published chapter, answer reproducibility issues, and follow up on the most common blocker. 发布后先分享一节实际实验，再根据反馈迭代。

## Trial-reader prompt / 试读任务

1. Without asking the maintainer for a command, start the homepage demo and run `hello.elf`. Record where setup was unclear and the time **after dependencies were ready** to the first exit marker. Also record the installation result separately.
2. Choose lesson 06, 13 or 15. Follow the lesson without opening the Orange Book. Send back the command that produced your first required result and describe one mechanism in your own words.
3. Report the first obstacle with host, revision and a small sanitized excerpt. Do not send a full machine image or personal data.

1. 只看首页启动并执行 `hello.elf`。分别记录安装是否成功、**依赖就绪后**多久首次看到退出标记，以及哪一步不够清楚。
2. 选第 06、13 或 15 课，不打开橙皮书，发回第一次验收成功的命令，并用自己的话解释一个机制。
3. 记录第一个阻塞点、宿主环境、SHA 与脱敏的小段日志。不要发整机镜像或个人数据。

Judge success by whether first-time readers can run the demo and finish a lesson, not by an unverified star forecast. 先以首次启动和独立做完一课为指标，不承诺 Star 数。

## GitHub About / 仓库简介草稿

> Build a RISC-V OS from scratch, then run your own program from disk. 19 hands-on, reproducible lessons in English and Chinese.

> 从第一条启动指令写到 Shell 从磁盘运行自己的程序。19 节可复现的中英双语 RISC-V 操作系统实验。

Topic suggestions: `osdev`, `riscv`, `qemu`, `operating-systems`, `education`, `systems-programming`.

## Release notes / 版本说明草稿

> **Learn OS by Building One** now has a self-contained 19-lesson course from bare RV64 boot to loading a disk ELF. Run the interactive demo first, then build incrementally from an empty repository or replay a pinned lesson. Each lesson includes an exercise and expected evidence. Existing Orange Book material remains a deeper reference; the kernel baseline is unchanged by the course redesign.

> **Learn OS by Building One** 提供从 RV64 裸启动到磁盘 ELF 的 19 节独立动手课。先运行交互演示，再从空仓库逐步实现或按固定提交复跑；每课都有练习与可检查的结果。橙皮书继续用于深读，课程改造不改变内核基线。

Add the actual candidate SHA, runner results, supported host and official release URL after release; don't copy an old run into the notes. 通过发布检查后再补实际 SHA、CI 和版本链接。

## Share drafts / 分享稿

**English** — What changes when you replace a program on disk without rebuilding its OS? In Cortex-Σ's disk ELF lesson, edit a RISC-V app, keep the kernel hash unchanged, boot a new fixture disk, and watch your program return to `cortex>`. The other lessons show how the boot path, virtual memory, scheduling and filesystem make that run possible. [Try the lab](../learn/15-disk-elf/README.md).

**中文** — 不重编操作系统，能不能让它运行自己改过的程序？Cortex-Σ 第 15 课用两张镜像做对照：改 RISC-V 应用，核对内核哈希不变，再看到自己的消息和 Shell 提示符。前面的实验拆开解释启动、虚拟内存、调度和文件系统如何支撑这次运行。[动手试这节课](../learn/15-disk-elf/README.zh-CN.md)。
