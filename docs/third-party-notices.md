# 第三方来源与许可清单

本清单记录《橙皮书》中的技术引用，以及复现时安装的外部工具。引用平台约定、接口或架构不等于把上游实现编入 Cortex-Σ。下表所列外部工具由 Ubuntu 软件包提供，不随本仓库分发；所列技术资料以链接引用，不在仓库内再分发文档原件。

## 工具与平台

| 来源 | 用途 | 许可证与归档依据 | 修改或再分发 |
| --- | --- | --- | --- |
| [Ubuntu](https://ubuntu.com/legal/intellectual-property-policy)、[WSL](https://github.com/microsoft/WSL) | 宿主环境与软件包来源 | Ubuntu 各软件包按组件许可；WSL 见其仓库与安装发行版所附许可 | 不修改、不打包宿主环境；[实测版本](../evidence/ch01/env_version.log) |
| [QEMU 10.2.1](https://gitlab.com/qemu-project/qemu/-/blob/v10.2.1/COPYING) | 启动 RISC-V `virt`，模拟 UART 和 virtio-blk，并提供 GDB stub | 上游 `COPYING` 以 GPL-2.0 为主，部分组件有各自许可；Ubuntu 打包版权见 `/usr/share/doc/qemu-system-riscv/copyright` | 不修改、不分发 QEMU；仅用命令行参数设置虚拟机 |
| [GNU GCC](https://gcc.gnu.org/onlinedocs/gcc/Copying.html)、[Binutils](https://www.gnu.org/software/binutils/)、[GDB](https://www.sourceware.org/gdb/)、[Make](https://www.gnu.org/software/make/) | 交叉编译、链接、ELF 检查、调试与构建 | 工具主要采用 GNU GPL；运行时库、文档等按各包注明的条款和例外，见系统对应包的 `/usr/share/doc/<包名>/copyright` | 不改动工具；内核使用 freestanding 构建，链接不包含宿主启动文件或标准库 |
| [Git](https://git-scm.com/about/free-and-open-source)、[Python 3](https://docs.python.org/3/license.html) | 阶段版本管理；宿主端测试、镜像与基准脚本 | Git 项目采用 GPL-2.0；Python 解释器与标准库许可见 Python 文档及发行包 | 仅运行已安装的工具；项目 Python 脚本不随附解释器或额外第三方包 |
| [Python-Markdown](https://python-markdown.github.io/) | `make web` 把 `book/src` 的 Markdown 渲染成静态站点 | BSD-3-Clause，见上游 `LICENSE` | 仅构建期使用，不分发库文件；通过 Ubuntu `python3-markdown` 或 `pyproject.toml` 的 `web` extra 安装 |
| [Prism.js 1.29.0](https://prismjs.com/) | 在线橙皮书的代码高亮 | MIT；许可证副本随文件保存在 `web/assets/vendor/prism/LICENSE` | 原样打包进 `web/assets/vendor/prism/`，随站点产物分发；版本记录在 `docs/site.md` |

## 文档和设计参考

| 来源 | 在书中的用途 | 许可与使用方式 |
| --- | --- | --- |
| [Gitflow 原文](https://nvie.com/posts/a-successful-git-branching-model/) | 第 18 章的分支与回合流程 | 链接引用；本书按示例仓库的 `main`/`develop` 和 GitHub PR 工作方式改写流程，不转载原文或插图 |
| [RISC-V ISA 手册](https://github.com/riscv/riscv-isa-manual/blob/main/LICENSE)、[已发布规范](https://docs.riscv.org/reference/isa/) | 特权级、CSR、Sv39、Sstc、原子操作与访问位语义 | 规范的许可见上游 `LICENSE` 和具体版本的版权声明；用于解释硬件接口，不分发规范原件 |
| [QEMU virt 文档](https://www.qemu.org/docs/master/system/riscv/virt.html)、[QEMU v10.2.0 源码](https://github.com/qemu/qemu/tree/v10.2.0) | RAM、UART、虚拟设备和时间基准的约定；本书的运行版本为 10.2.1 | 阅读平台文档、`virt.c` 和 ACLINT 定义，源码条款见上游 `COPYING` 及各文件声明；引用的是平台约定，不随仓库分发 QEMU 源文件 |
| [OASIS Virtio 1.2](https://docs.oasis-open.org/virtio/virtio/v1.2/virtio-v1.2.html) | 第 11 章的现代 MMIO、队列、块请求和扇区单位 | 按规范首页的 OASIS 版权与使用条款；本书说明协议并实现教学用驱动，不转载规范 |
| [ELF gABI](https://gabi.xinuos.com/elf/08-pheader.html) | 第 15 章的 ELF64 程序头、装载段与权限 | 以发布页的版权和许可声明为准；用结构字段和约束解释本书的受限加载器 |
| [Linux Kernel Internals](https://www.kernel.org/doc/mirror/lki.pdf)、[seL4](https://docs.sel4.systems/projects/sel4/)、[MirageOS](https://mirageos.org/docs/technical-background)、[Unikernels 论文](https://anil.recoil.org/papers/2013-asplos-mirage/) | 第 19 章的三个架构参照 | 论文与文档按各发布物自己的声明使用；Linux、seL4、MirageOS 的源代码许可不替代文档许可，也不适用于本项目自有代码。本书不重新分发这些材料 |

项目增量可按[章节源码](../book/src/README.md#chapter-index)核查；[历史索引](../book/src/README.md#historical-snapshots)保留原始验收版本。若团队另外使用了第三方源码、图片、数据、模型或 AI 辅助内容，提交前应单独补记来源、版本、许可、用途、采用与修改内容及人工验证；本清单不代替个人 AI 使用记录或贡献说明。

本清单只说明第三方材料，不替代项目授权声明。Cortex-Σ 自有源码采用 MIT（[LICENSE](../LICENSE)），橙皮书与工程文档采用 CC BY-SA 4.0（[LICENSE-DOCS](../LICENSE-DOCS)）；`docs/course/` 中的课程提交记录不在上述许可范围内。对外发布前仍应核对随产物实际分发的材料是否还需附带版权或许可证副本。
