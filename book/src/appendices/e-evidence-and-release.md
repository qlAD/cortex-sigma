<a id="appendix-e"></a>

## E　验收证据与发布检查

| 想证明什么 | 查哪份记录 |
| --- | --- |
| 工具链和初始化目录 | `evidence/ch01/env_version.log`、`evidence/ch01/repo_tree.log` |
| 自研引导和特权级切换 | `evidence/ch02/qemu-boot.log`、`evidence/ch04/gdb-traps.log` |
| 用户态、地址空间与线程切换 | `evidence/ch06/gdb-user-abi.log`、`evidence/ch07/gdb-switch.log`、`evidence/ch08/gdb-threads.log` |
| 三核、时钟抢占与锁交接 | `evidence/ch09/gdb-preempt.log`、`evidence/ch10/gdb-sync.log` |
| 磁盘、文件、换页和 Shell | `evidence/ch11/` 至 `evidence/ch15/` 中的原始日志 |
| 综合回归、GDB 与现场 Shell | [第 16 章历史证据](../../../evidence/ch16/run01)：五组 `summary.log`、独立 GDB 记录与 `shell-interactive.log` 各自核对 |
| 同一干净提交的回归和性能数据 | [第 17 章干净复跑](../../../evidence/ch17/run02-clean)：两份清单、八种回归构建、两组样本和原始串口日志；`regression01`、`bench01` 为历史开发记录 |

### 发布检查

先记录候选源码 SHA、干净工作区、编译开关、工具版本及产物哈希。对实际发布候选复跑五组宿主回归；声称复查了 GDB、Svade 或交互 Shell 时，另附实际日志。性能结果保留全部原始样本并标明预热轮次。`build/` 内容可用源码和命令重建；需要随版本交付的镜像或二进制另作为发布产物保存。对外分发前还要核对[第三方来源与许可](../../../docs/third-party-notices.md)及项目自己的授权。

按第十八章使用 `release/* → main` 的合并提交打版本标签，确认发布修正也已进入 `develop`。日志只证明本轮实际观测到的工程状态，不代替 GitHub Release、课程提交或教师验收的凭据。

### 课程交付检查

| 类别 | 提交前核对 |
| --- | --- |
| 团队与过程 | 实际课程团队为 **3–5 人**，指定队长。最终检查前至少有 8 次有实质内容的阶段提交；准备《选题与需求分析》《方案与环境准备》《开发日志》，确认最终包里实际存在，不用示例替代。 |
| 工程与复现 | README、完整源码、构建与运行入口、测试、必要资源和明确的版本信息。范例用[复现指南的 WSL 2 / Ubuntu 26.04.1 原生流程](../../../docs/reproducibility.md)替代容器，免 KVM，用 QEMU 软件模拟和本地 GDB；仓库不声称提供已验证的 Dockerfile。完整工具版本以[环境日志](../../../evidence/ch01/env_version.log)为准。 |
| 成果与测试 | 综合内核方向须完整构建和启动，至少覆盖 4 类核心机制并完成 1 项增强。附该方向成果报告、自动测试、原始日志和基准分析；历史实验与当前候选验证分开标注。演示稿 8–12 页，演示视频不超过 8 分钟。 |
| 贡献与素材 | 附个人贡献说明、AI 使用记录（包括人工验证；未使用则如实注明）、[第三方来源与许可清单](../../../docs/third-party-notices.md)；由实际团队补全附加使用的资料、授权与修改项。 |
| 提交与确认 | 按课程要求命名 `班级_方向_团队编号_项目简称.zip`，检查 `README`、`source/`、`scripts/`、`tests/`、`docs/`、`evidence/` 等目录，另保留课程提交和教师检查凭据。 |
