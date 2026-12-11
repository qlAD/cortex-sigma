# Evidence

This directory preserves raw experiment records from the development history.
It is historical evidence, not a claim that the current `source/` tree passes.

| Path | Contents |
| --- | --- |
| `ch01/` … `ch15/` | Per-lesson environment records, serial logs, and GDB transcripts |
| `ch16/run01/` | Five-host-regression run, independent GDB record, interactive Shell |
| `ch17/regression01/`, `ch17/bench01/` | Historical development runs |
| `ch17/run01/`, `ch17/run02-clean/` | Clean-candidate regression and benchmark runs |

Rules for new evidence:

- Create a new directory; never overwrite an archived run.
- Name runs `run-NN-purpose` (for example `run-03-benchmark`).
- Record the commit, tool versions, build flags, and working-tree changes.
- Do not include credentials, personal paths, or system disk images.
- Re-verify the current tree separately with `make check-current`; archived
  logs never replace a fresh run.
