# 第一篇　从空仓库到自研启动

<a id="lab-ch01"></a>

## 第 1 章　新建 Cortex-Σ 仓库

本章区分运行构建工具的**宿主**和执行 RV64 指令的 **QEMU 来宾**。结束时应能运行交叉工具链，并拥有一个不含内核的本地学习仓库。不需要注册账号或上传课程材料。

### 1.1　准备 WSL 2 与 RISC-V 工具链

在 **Windows PowerShell** 中执行以下命令。先确认 Ubuntu 对应行的 `VERSION` 为 `2`，再打开该发行版。如果列表显示的名称有所不同，把命令中的 `Ubuntu` 替换为实际名称。

```powershell
wsl --list --verbose
wsl -d Ubuntu
```

进入 **Ubuntu 的 Bash** 后，执行本章其余终端命令。全书验收基线为 **WSL 2 / Ubuntu 26.04.1 LTS / QEMU 10.2.1 / GCC 15.2.0**；完整版本见 [环境日志](../../../evidence/ch01/env_version.log)。在 Ubuntu 26.04 系列使用以下安装命令。其他版本不是本书的取证环境：第 4 章起需 QEMU 支持 `rv64,sstc=true`，第 13 章的可选 Svade 对照还需 `svade`、`svadu` CPU 属性。

```bash
sudo apt update
sudo apt install -y git make gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu qemu-system-riscv gdb-multiarch python3
```

> 如果默认软件源访问缓慢，可以换用与当前 Ubuntu 发行版和架构匹配的镜像。先用 `cat /etc/os-release` 查看发行版代号，备份当前 APT 源配置，再按镜像站对应页面的说明修改软件源并重新执行 `sudo apt update`。

运行下面各条命令。每项工具都应输出版本信息；将自己的工具版本随实验记录。

```bash
git --version
make --version | head -n 1
riscv64-linux-gnu-gcc --version | head -n 1
riscv64-linux-gnu-ld --version | head -n 1
qemu-system-riscv64 --version | head -n 1
gdb-multiarch --version | head -n 1
python3 --version
```

### 1.2　建立独立的学习仓库

先解压或克隆 Cortex-Σ；从它的根目录开始下面这段。参考仓库保留这本书和可运行代码，自己的实现放在新目录 `cortex-learner/`。`.gitkeep` 是普通文件，只为 Git 保留空目录。这里只初始化新仓库，不碰参考仓库的 Git 设置。

```bash
ref=$(pwd -P)
mkdir ../cortex-learner &&
  cd ../cortex-learner &&
  cp -R "$ref/course/lessons/01-setup/." . &&
  git init -b main &&
  git add -- .gitignore source tests benchmarks &&
  git -c user.name='OS Learner' -c user.email=learner@example.invalid \
    -c commit.gpgSign=false commit -m 'Lesson 01: 课程骨架' &&
  git switch -c develop
```

后续提交请使用自己的署名。本地学习过程中可以直接提交阶段成果；团队需要协作或发布时再阅读[第 18 章](18-release.md#lab-ch18)，课程项目的要求见[附录 E](../appendices/e-evidence-and-release.md#appendix-e)。只想复跑已有章可以跳过初始化。

<a id="verify-ch01"></a>

### 1.3　检查工具与空骨架

`riscv64-linux-gnu-gcc -dumpmachine` 应报告 `riscv64-linux-gnu`。如果结果是 x86-64，先检查是否调用了宿主 GCC，不要通过更改内核编译开关来弥补。`nm` 与 `readelf` 查看 ELF 文件，GDB 通过 QEMU 调试正在运行的来宾。

```bash
riscv64-linux-gnu-gcc -dumpmachine
git status --short --branch
git branch -v
git ls-files
mkdir -p build
touch build/tool-check
git check-ignore build/tool-check
PYTHONPATH="$ref" python3 -m tools.course verify 01 --tree "$PWD"
```

三个源码目录只有占位文件，工作区应没有未提交文件。**练习：** 解释为什么 `build/tool-check` 被忽略、为什么它不该出现在章间差异里。记录工具版本或团队需要的环境日志时，参照[原始环境记录](../../../evidence/ch01/env_version.log)，不要拿旧日志冒充本轮结果。

