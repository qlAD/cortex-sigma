# 19 · Compare three kernel designs

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`8fce588`](https://github.com/qlAD/cortex-sigma/tree/8fce5888fea38dd5e08eeb78cd8818010f916162). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-19-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 8fce5888fea38dd5e08eeb78cd8818010f916162 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

## Question: if the disk driver stops responding, who can recover?

Use a real command to compare architectures, not a list of slogans. The lab measures only Cortex-Σ's monolithic path. Microkernel and unikernel outcomes below are **design predictions**, not measured speed or benchmark claims. Before running, predict where the access decision for `private.txt` takes place and what runs in U-mode after `run hello.elf`.

## Get evidence from one implementation

```bash
make -C source BUILD="$run/arch" CPUS=3 SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0 all shell-app
set -o pipefail
python3 -B tests/ch15_shell.py "$run/arch/shell-app.elf" --kernel "$run/arch/kernel.elf" \
  | tee "$run/arch.log"
```

Find `permission denied` following `cat private.txt` and `run private.txt`; find `loaded from disk: hello.elf`, `data and bss OK`, `exit=0x07` and the resumed prompt. Under `source/`, trace `kernel/shell.c:run_file` → `kernel/elf_load.c:elf_load` → `fs/fs.c` → `drivers/virtio_blk.c`, then the U-mode execution and `shell_user_trap` return. The filesystem checks permissions before the ELF loader transfers control. Mark the U/S transitions separately from ordinary C calls inside S-mode. The host check is about supported commands and bytes, not driver-crash recovery.

## Produce a design comparison

Make one row per architecture for the same user operation (`run hello.elf`) and the denied operation (`run private.txt`). For each, name the execution domains, IPC or function calls, owner of the permission decision, valid buffers and device/DMA ownership, error receiver, and unit that can be restarted or updated. Then simulate a driver that returns no completion: what times out, who receives the error, and what must happen to an in-flight request before a retry? Use the following checkpoints to grade your answer:

- **Monolithic (observed path):** the S-mode shell, filesystem, driver and ELF loader use ordinary calls in the same privileged domain; the launched application is U-mode. The device queue/waits are in the kernel. Cite the serial output and a concrete function for permission checking. A driver bug can affect the entire kernel; observing normal errors does not prove fault isolation.
- **Microkernel (proposed split):** identify the kernel's IPC/capability role and a userspace storage driver/service. Describe which capability/handle conveys visitor rights, which server receives the request and owns buffers, and how a supervisor could restart a driver and resolve outstanding requests. Service isolation does not automatically make all retries safe.
- **Unikernel (proposed split):** explain which application, filesystem and driver are linked into one image and what outside boundary the hypervisor provides. If you remove dynamic loading, the workload changed from choosing a program at runtime to building it into the image. State the trade-off and say which unit must be redeployed if the driver fails.

**Finish:** separate statements supported by your log from predicted behaviors. If your comparison says the shell runs in U-mode or calls the block device directly from the app, redraw the boundary using the source trace. You have gone from the first boot instruction to a disk program and can now reason about the design, not just reproduce it.

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch19>) · [Previous 18](../18-release/README.md) · [Back to course](../README.md)
