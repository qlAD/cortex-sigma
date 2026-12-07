# 11 · Virtio block I/O and swap slots

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`5da84dc`](https://github.com/qlAD/cortex-sigma/tree/5da84dc9ac07a39b64f2b5104a546170dcaba078). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-11-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 5da84dc9ac07a39b64f2b5104a546170dcaba078 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 10’s result (reference `4141a7e`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: how do you know the bytes reached the disk and not just a RAM buffer?

Virtio shares a descriptor ring between the kernel and an emulated device. This lesson uses a modern MMIO block device and polls for completion; the durable test is a reboot against **the same disk**, plus inspection by the host. Predict which sectors should change if you write the first and last valid swap slots.

## Implement it

1. In `source/drivers/virtio_blk.c`, find the block MMIO device, complete the status/feature handshake (including modern `VERSION_1`), and configure a queue with descriptor, available and used rings. The descriptor chain describes a request header, the data buffer, and the device-written status byte. Set descriptor write flags based on the **device's** access direction.
2. Publish the available index after the descriptors are visible, fence before notifying, and wait for the used index with a deadline. Validate completion and status before using the data. This first driver serializes requests; do not pretend it is a concurrent queue engine.
3. In `source/abi/disk_layout.h`, use 512-byte sectors: scratch is 0, the filesystem owns `[1,12288)`, swap owns `[12288,16384)`. `source/mm/swap.c` maps one 4 KiB page to eight sectors and checks capacity and slot bounds. The 8 MiB image has 512 legal swap slots, numbered 0–511, even if a larger backing device is present.
4. In `source/kernel/disk_test.c`, write known patterns to allowed sectors and read back. Boot against the same image to distinguish the initial path from the reboot path. The host test verifies bytes and checks missing, too-small, and larger-image boundary cases.

```bash
make -C source BUILD="$run/disk" CPUS=3 all
python3 -B tests/ch11_disk.py "$run/disk/kernel.elf"
```

Pass means `[host] ch11 disk regression passed` and that protected bytes didn't change. **Exercise:** compute the first sector of slot 511 and its last sector; explain why slot 512 is rejected even if the device has spare sectors. If QEMU reports no suitable device, check the modern `virtio-mmio.force-legacy=false` option; if the queue stalls, examine the descriptor directions, address units and publish/notify ordering. Never point the kernel at a real disk. The validator owns its temporary images; the Make-generated image isn't used by it.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 11 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch11>) · [Previous 10](../10-locks/README.md) · [Next 12](../12-filesystem/README.md)
