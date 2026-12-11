# Contributing

## Report a reproduction problem

First say which entry point you used: **an Orange Book lesson**, **your own
implementation**, or **the root quickstart**. They may use different Makefiles
and success markers.

1. Read the [Orange Book](book/src/README.md) and the
   [reproducibility guide](docs/reproducibility.md); retry with a new build
   directory and a disposable image.
2. Include the lesson, project revision (`git rev-parse HEAD` when available),
   host/WSL version, QEMU and cross-GCC versions, exact command, expected and
   actual results. Say whether you edited sources, and attach the smallest
   useful log.
3. Remove credentials, private paths, and personal information. Do not upload
   real disks, team reports you may not redistribute, or evidence you lack
   rights to share.

## Edit a lesson

Edit the reference source or tests under `course/lessons/NN-*/`. Update the
corresponding file under `book/src/lessons/` only when steps, output,
explanations, or acceptance criteria change. Ordinary fixes do not edit
`course/manifest.json`, and no lesson gets its own README.

```bash
make test                         # tooling tests
python3 -m tools.course verify 05 # check the chapter you edited
python3 -m tools.course patch 05  # teaching diff from chapter 4 to 5
```

`patch 05` is **not** the diff of your edit. If a later lesson shares the same
bug, use `propagate`; it reads the current working tree of the source lesson
against a local baseline commit.

```bash
# Preview first; select only later lessons that really need the same fix.
python3 -m tools.course propagate 05 --to 06 08 --path source/mm/swap.c
# Review, then apply only clean merges.
python3 -m tools.course propagate 05 --to 06 08 --path source/mm/swap.c --apply
python3 -m tools.course verify 06
python3 -m tools.course verify 08
```

Preview is the default. A conflicting lesson is left untouched and the command
exits non-zero; with explicit `--apply`, other clean lessons still update. Review
the merged source and `git diff`: a textual merge is not proof of correctness.
`verify NN --tree /path/to/learner` checks a reader's own implementation.

Changes to the final kernel under `source/` also require
`make check-current`. CI additionally checks that the dynamic teaching diffs
compose from the empty skeleton and that all 19 lessons verify. GDB sessions,
real terminals, and design answers still need human review.

## Edit the book

The Orange Book is split under `book/src/`; GitHub links point into those files.
Do not hand-edit generated output under `dist/` or `site/`.

```bash
python3 -m tools.book.check_links
python3 -m tools.book.build           # dist/orange-book.md
python3 -m tools.book.build --html    # requires mdBook, writes build/mdbook/
sudo apt install -y python3-markdown  # only for the static website
make check-web                        # website builder tests
make web                              # site/ (see docs/site.md)
```

Keep one editable source. If a layout change affects GitHub browsing, verify the
lesson index and internal anchors after the edit. Website templates and assets
live under `web/`; never hand-edit `site/` or `build/mdbook/`.

## Naming and layout rules

- C, assembly, and Python files: `snake_case`.
- Shell and Markdown files: `kebab-case`.
- Website files under `web/`: `kebab-case` (for example `book-page.html`).
- Lesson directories: `NN-kebab-case`, declared in `course/manifest.json`.
- QEMU regressions: `test_<mechanism>.py` under `tests/qemu/`.
- New evidence runs: `run-NN-purpose`; never overwrite an archived run.
- Never add `final`, `new2`, `temp`, `misc`, `utils`, or `common` files; use a
  specific domain name instead.
- Keep `.gitkeep` only in the three empty scopes of lesson 01.
- Do not add a README inside a lesson; teaching material belongs in `book/`.

## Project tasks and cleanup

The root `Makefile` aggregates existing entry points and does not replace the
chapter Makefiles. `make check-fast` checks the book, tooling, and patch chain;
`make check` also re-runs all lessons and the final QEMU regressions. `make web`
generates the static site, and `make check-web` runs its builder tests; both
require `python3-markdown`.

Build and verification logs are kept under `build/`. `make clean` only previews
directories created by course verification, Quickstart, and the full-system
regression; `make clean-apply` removes exactly that list. Manually named build
directories are never touched.

## Tests

```bash
make test                                  # all tooling tests
python3 -m unittest tests.tooling.test_book -v
python3 -m unittest tests.tooling.test_web -v
python3 -m unittest discover -s tests/tooling -t . -v
```

The website test skips itself when `python3-markdown` is unavailable, so the
default tooling suite stays dependency-free.

Tests must not depend on the repository's commit history, must not write outside
`build/`, and must not open a caller-supplied disk image.

## Licensing

Source code is MIT; the book and project documentation are CC BY-SA 4.0. By
contributing you agree your changes are released under those terms. Course
submission files under `docs/course/` are administrative records and outside
that grant; do not add third-party material unless its license permits
redistribution.
