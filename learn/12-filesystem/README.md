# 12 · CortexFS and persistence

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`56fa5fd`](https://github.com/qlAD/cortex-sigma/tree/56fa5fd2c07ffa05610042128424c7157e866f52). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-12-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 56fa5fd2c07ffa05610042128424c7157e866f52 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 11’s result (reference `5da84dc`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: what must be on disk before a filename is useful?

Separate the mapping name → inode from metadata and payload. A root-directory entry points to an inode; the inode carries length, owner, mode and extent. Predict what a non-owner can do to `0600` versus `0644` when the names are both visible.

## Implement it

1. In `source/fs/fs.c`, address filesystem blocks relative to the region from lesson 11. Use block 0 for the superblock, 1 for inodes, 2 for root entries, and fixed extents from block 3. Keep the format small: one root directory, files up to 32 KiB, no journal. Use range checks before translating offsets to sectors.
2. `fs_mount` formats a blank superblock, initializing table blocks before publishing the superblock. On an already initialized disk validate geometry, inode bounds/modes, and directory references; malformed nonblank metadata must be rejected, not repaired by formatting over it.
3. Separate `lookup` and `fs_stat` from data operations. `fs_create` records an inode and directory entry; `fs_read` clips to EOF and handles sector boundaries; `fs_write` updates bytes and size for the fixed extent. In `can_access`, choose the owner or other mode bits and check read/write; this is not the full Unix UID/GID or directory permission model.
4. In `source/kernel/fs_test.c`, exercise persisted public/private files, then run the host test through a fresh boot and a second boot on the same image. Inspect named files and the protected areas; inject only the provided test fixtures into disposable images.

```bash
make -C source BUILD="$run/fs" CPUS=3 FS_DEMO=1 all
python3 -B tests/ch12_fs.py "$run/fs/kernel.elf"
```

Look for `[host] ch12 filesystem regression passed`, a first format and later mount, cross-block/EOF checks and invalid-metadata rejections without overwriting the image. **Exercise:** identify a data extent by following one directory entry and inode in the fixture; explain why a successful `lookup` is not enough to authorize reading it. A second format instead of a mount means the fixture was reset or persisted metadata isn't accepted. This experiment verifies normal persistence and rejection, not crash consistency under arbitrary power loss.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 12 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch12>) · [Previous 11](../11-virtio/README.md) · [Next 13](../13-swap/README.md)
