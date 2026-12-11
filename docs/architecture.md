# Architecture · 工程结构

Cortex-Σ separates four concepts that must not be mixed:

| Path | Role |
| --- | --- |
| `source/` | Current final kernel and its user workloads |
| `course/` | Complete, independently runnable lesson reference snapshots |
| `book/` | The only editable source of the Orange Book |
| `web/` | Static site templates, styles, scripts, and vendored assets |
| `site/` | Generated website output (never committed) |
| `evidence/` | Immutable historical experiment logs |

The final kernel is maintained independently from the lesson trees: module names
and layout may evolve in `source/` without rewriting historical chapters.

## Final kernel

```text
source/
├── abi/          Kernel/user shared ABI constants
├── arch/riscv64/ Boot entry, M→S transition, trap entry, linker script
├── drivers/      UART and modern virtio-blk
├── fs/           CortexFS
├── kernel/       Init, traps, scheduling, syscalls, shell, ELF loader
├── mm/           Page allocator, address spaces, pager, swap
├── selftest/     In-kernel assertions used by lesson builds
└── user/         Embedded workloads, disk app, linker scripts
```

Headers are included with repository-relative paths from the `source/` root
(`#include "mm/address_space.h"`), and every component owns its header.

## Course and book

`course/manifest.json` is the single source of truth for lesson numbers, slugs,
titles, reference paths, and checkers. The Orange Book is split under
`book/src/` and rendered by `python3 -m tools.book.build`. Generated files
(`dist/`, `site/`, `build/mdbook/`) are never committed.

## Tooling

`tools/` is importable project code, not a collection of loose scripts:

- `tools/course/` — manifest validation, patches, propagation, lesson checks
- `tools/book/` — link checking and book rendering
- `tools/web/` — SUMMARY parsing, Markdown rendering, and static site generation
- `tools/artifacts/` — safe cleanup of disposable `build/` directories

User-facing entry points are the root `Makefile`, `scripts/quickstart.sh`, and
`scripts/release-practice.sh`.
