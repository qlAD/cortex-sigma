# 17 · Paging under two residency budgets

[Course](../README.md) · [简体中文](README.zh-CN.md)

> **Reference snapshot:** [`d0c5df1`](https://github.com/qlAD/cortex-sigma/tree/d0c5df1638b4270727c3da2d87eea1c761b1654a). For standalone replay, start at the root of the reference clone and run the block below. `$run` holds this lesson’s outputs, and the source paths below are relative to the lesson tree.

```bash
ref=$(pwd -P)
mkdir -p "$ref/build"
run=$(mktemp -d "$ref/build/lesson-17-XXXXXX")
git -C "$ref" worktree add --detach "$run/tree" d0c5df1638b4270727c3da2d87eea1c761b1654a && cd "$run/tree"
printf 'Artifacts: %s\n' "$run"
```

**Build track:** Stay in your own repo at lesson 16’s result (reference `d4067bd`); skip the `worktree add` above. Set `ref` to the absolute path of your reference clone and `run=$(mktemp -d)` for fresh outputs. Try the implementation first; see [reference patches](../README.md#reference-patches) to compare or catch up. Run the lab commands at the root of the tree you are testing.

## Question: if there are fewer evictions, is it faster?

Keep the six-page workload and disk fixture constant; change only the residency budget from three to five. Predict what must happen to the peak and to `out - in` after all six pages have been materialized but before cleanup. Elapsed time includes emulator and host effects; treat it as a separate observation, not a correctness assertion.

## Implement a controlled comparison

1. Expose `ANON_LIMIT` in `source/Makefile` and pass it consistently to the pager and demo. Move the verification marker to a complete kernel line so the harness need not infer a result from user characters interleaved with diagnostics. In the end-of-workload stats record budget, zero faults, swap-in/out, peak and related counters; keep the cleanup checks.
2. In `benchmarks/ch17_paging.py`, use the same page patterns and disk verification as the correctness test. Reinitialize the fixture for each boot; run one warmup for each budget, then alternate execution order between rounds. Save the exact two ELFs' hashes and tool versions. Keep every sample; calculate timing summaries from samples, not warmups.
3. Run the lesson 16 correctness gate **from this same snapshot** before benchmarking. Keep separate build directories for different values of `ANON_LIMIT`. Two `--runs 1` samples are sufficient for a smoke check, not for a claim about typical time. The block below collects ten measured runs per budget.

```bash
bash tests/ch16_demo.sh "$run/regression" && (
  for budget in 3 5; do
    make -C source BUILD="$run/limit-$budget" CPUS=3 FS_DEMO=1 FILE_DEMO=0 \
      PAGING_DEMO=1 SHELL_DEMO=0 PAGING_FAULT_TEST=0 ANON_LIMIT="$budget" all || exit 1
  done
  python3 -B benchmarks/ch17_paging.py "$run/limit-3/kernel.elf" \
    "$run/limit-5/kernel.elf" --out "$run/benchmark" --runs 10
)
```

Inspect `summary.log` and `samples.csv`. The CSV contains 22 data rows at the default measurement count: two warmups and ten samples per budget. Both variants restore all patterns and clean up. At the report boundary, `peak=budget` and `out-in=6-budget`. The lower number of evictions the reference comparison shows for the wider budget is a workload observation, not a general performance guarantee.

**Exercise:** compute the count balance for every measured row and compare ranges of times, excluding warmups. If durations overlap, say that; do not turn a median into a speed claim on its own. A wrong budget or missing marker usually means reused objects or a checker from another snapshot. If a data or image check fails, stop and fix correctness before reading any timing.

Run the course checker against **this tree**; do any GDB, interactive input, or exercise separately as above:

```bash
python3 "$ref/scripts/learn.py" verify 17 --tree "$PWD"
```

[Orange Book deep dive (optional, Chinese)](<../../Cortex-Σ 从零到一橙皮书.md#lab-ch17>) · [Previous 16](../16-integration/README.md) · [Next 18](../18-release/README.md)
