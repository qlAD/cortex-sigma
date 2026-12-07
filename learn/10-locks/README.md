# 10 · Atomics, spinlocks and mutexes

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`4141a7e`](https://github.com/qlAD/cortex-sigma/tree/4141a7ea65fbcbb96af98f9f1e2fec6f725d048e). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-10-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" 4141a7ea65fbcbb96af98f9f1e2fec6f725d048e && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 09’s result (reference `7a157aa`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: spinning and blocking both wait; who can make progress?

Use a short shared counter to show cross-hart synchronization, then a mutex where B must stop being runnable while A owns the resource. Predict the final counter for three harts doing 2,000 increments each, and predict the ownership order when A releases the lock.

## Implement it

1. In `source/kernel/sync.c`, rendezvous on per-hart `ready` and `done` flags using release stores and acquire loads. One counter uses `__atomic_fetch_add(..., __ATOMIC_RELAXED)`; atomic arithmetic suffices for its value. Protect the other `++counter` with a spinlock: acquire exchange to take it, release store to drop it. Check both counters **after** all `done` flags, not at a guessed delay.
2. For the user mutex in `source/kernel/user.c`, track owner and waiter under a single boot-hart scheduler. On contention, save B's return frame/PC, mark it blocked, and pick a different runnable thread. A busy-waiting B would waste its time slice and could prevent useful progress.
3. On unlock, transfer ownership to B before making it runnable. The return from B's lock syscall means it already owns the lock. In the user demo, A writes `42` before transferring ownership; B must read it after waking. This is a constrained one-waiter teaching mutex, not a general SMP userspace synchronization API.

```bash
make -C source BUILD="$run/locks" CPUS=3 qemu
```

Check `atomic and spinlock counters match`, `acquired A → blocked B → handoff A -> B`, and `B woke with ownership and read 42`, followed by both zero exits and reclamation. Exit QEMU as before. **Exercise:** say what breaks if unlock makes B runnable but leaves a null owner; is the syscall return contract still true? Missing B progress usually means the state or waiter's saved PC was not advanced; mismatched counters suggest missing atomics, lock ordering, or the done barrier.

To see the counts, use the same build with `qemu-gdb` and `gdb-multiarch -q "$run/locks/kernel.elf"`. Expect `6000` in each at `user_run`, after the kernel self-test.

```gdb
target remote 127.0.0.1:1234
hbreak *user_run
continue
p atomic_counter
p protected_counter
detach
quit
```

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 10 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch10>) · [Previous 09](../09-preemption/README.md) · [Next 11](../11-virtio/README.md)
