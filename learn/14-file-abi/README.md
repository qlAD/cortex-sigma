# 14 · The user file ABI

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`6181341`](https://github.com/qlAD/cortex-sigma/tree/618134190c82054707dcfae88bbbb62856391424). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-14-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 618134190c82054707dcfae88bbbb62856391424 && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 13’s result (reference `f9b9b26`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: why can't a kernel treat a user pointer as a C pointer?

A syscall crosses two boundaries at once: a file permission check based on kernel-owned identity, and a memory check based on the caller's address space. A valid FD does not make an invalid user range safe. Predict whether a read to user text should advance the file offset.

## Implement it

1. Extend `source/abi/syscall.h` without renumbering 1–5: `OPEN=6`, `READ=7`, `WRITE=8`, `CLOSE=9`. Maintain a kernel-owned table with UID and four descriptors numbered 3–6. Copy a bounded name into the kernel on open, retain the permitted mode and position, and reject unopened or incompatible FDs. `OPEN` opens an existing file; the kernel fixture creates files for this lesson.
2. In `source/mm/vm.c`, range-check overflow and every page involved. Require canonical user VA and U plus readable or writable permissions as appropriate. Copy across page boundaries, resolving anonymous faults (including swap-in) if allowed. A page translated early is not necessarily resident after faulting the next page; work on page-size chunks instead of treating the entire virtual range as one physical buffer.
3. In `source/kernel/file_syscall.c`, stage I/O in the bounded kernel buffer. For `READ`, validate output range, fetch bytes, copy to user, then advance by the actual count on success. For `WRITE`, copy all input first and then replace file contents; rejected input must never write the file. Recheck access using `table->uid`, not an identity argument supplied by user code. In this ABI `WRITE` replaces content and resets the handle offset; this is not POSIX append or `lseek`.
4. Embed `source/user/file_test.c`. Test owner/visitor, bad descriptors, invalid ranges and names crossing pages, EOF, and a 32-byte `roundtrip.bin`. Release the handles on exit. Run one build using swap-backed buffers and one with the fixed mappings.

```bash
make -C source BUILD="$run/pageable" CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=1 all
make -C source BUILD="$run/pinned" CPUS=3 FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=0 all
python3 -B tests/ch14_files.py "$run/pageable/kernel.elf" --pinned-kernel "$run/pinned/kernel.elf"
```

Expect `[host] ch14 file syscall regression passed`. Both user contexts exit with status 0, the second boot observes the exact `roundtrip.bin`, and the remainder of the file area stays unchanged. The paging build performs extra page-ins; the pinned version leaves the swap area unchanged. **Exercise:** find the invalid-output check in `file_read` and the successful offset update. Point to the test in `file_test.c` that shows a rejected copy does not consume the next bytes; distinguish `EFAULT` (memory) from `EACCES` (file rights). A guest panic instead of an ABI error suggests a path bypassing user-range validation.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 14 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch14>) · [Previous 13](../13-swap/README.md) · [Next 15](../15-disk-elf/README.md)
