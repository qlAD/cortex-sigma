# Cortex-Σ · 从零实现操作系统

[橙皮书](book/src/README.md) · [在线站点](https://qlad.github.io/cortex-sigma/) · [复现与调试](docs/reproducibility.md) · [English](README.md)

从第一条 RISC-V 启动指令写到用户态、调度、真实换页和文件系统，最后让自己的
Shell 从磁盘加载 ELF。课程共 19 章，**橙皮书是唯一的课程文档**；每章都自带
完整、可独立复跑的参考源码。

## 先跑起来

在 Linux 或 WSL 2 的 Ubuntu 26.04 使用 Bash。WSL 请把项目放在 Linux 文件系统；
路径不要含空格或逗号。QEMU 用软件模拟，不需要 RISC-V 真机、KVM 或 Docker。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu \
  qemu-system-riscv gdb-multiarch python3
# Ubuntu 的 qemu-system-riscv 软件包提供 qemu-system-riscv64 命令。
git clone https://github.com/qlAD/cortex-sigma.git
cd cortex-sigma
bash scripts/quickstart.sh
```

在 `cortex>` 输入 `ls`、`cat readme.txt`、`run hello.elf`。程序以 `0x07` 退出后
回到提示符。按 **Ctrl+A、再按 x** 退出 QEMU；来宾的 `quit` 只结束 Shell。脚本
使用一次性镜像，不要把内核指向真实磁盘。无终端时用
`bash scripts/quickstart.sh --check`。

## 开始学习

在[在线站点](https://qlad.github.io/cortex-sigma/book/)阅读橙皮书，或从
[第 1 章](book/src/lessons/01-setup.md)搭建工具链，或从
[章节索引](book/src/README.md#chapter-index)选一章复跑。`source/` 是最终版，
`course/lessons/` 是各章的参考树；不要混用。

## 工程结构

```text
source/        最终版内核和用户程序
course/        课程清单与可复跑章节源码
book/          橙皮书唯一可编辑源（可生成 dist/、site/ 或 build/mdbook/）
web/           网站模板、样式、脚本与本地化第三方资源
site/          生成的网站（不提交）
tests/         工具测试、QEMU 回归与共享夹具
benchmarks/    宿主性能测量
tools/         课程、教材与构建产物工具
docs/          工程文档与课程材料
evidence/      历史实验记录
```

常用任务：

```bash
make check-fast     # 教材链接、工具测试、逐章补丁链
make check-course   # 在 QEMU 中验收 19 章
make check-current  # Quickstart 加五组宿主回归
make check          # 以上全部
make book           # 生成 dist/orange-book.md；HTML=1 需要 mdBook
make web            # 生成 site/：官网与在线橙皮书
make check-web      # 网站构建器测试
make clean          # 预览可清理的临时构建目录
```

## 贡献与许可

修改章节或橙皮书前请读 [CONTRIBUTING.md](CONTRIBUTING.md)。源码采用 MIT
（[LICENSE](LICENSE)）；橙皮书与工程文档采用 CC BY-SA 4.0
（[LICENSE-DOCS](LICENSE-DOCS)）。`docs/course/` 下的课程提交记录不在上述许可
范围内。第三方来源见[许可清单](docs/third-party-notices.md)。
