# Benchmarks

`paging_residency.py` compares the same QEMU workload at two anonymous resident
page budgets (`ANON_LIMIT=3` and `ANON_LIMIT=5`). It rebuilds the fixture for
every round, warms both budgets once, alternates their order, and records every
sample in `samples.csv`; the summary excludes warm-up rounds.

```bash
make benchmark
python3 -m benchmarks.paging_residency LIMIT3 LIMIT5 --out build/bench-new
```

The manifest records kernel SHA-256 values, tool versions, host details, and the
working-tree state. Timings are host measurements, not architectural claims, and
`--runs 1` is only a smoke check.
