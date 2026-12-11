# Changelog

All notable project changes are recorded here. The course's historical evidence
keeps its own commit identifiers; this file records project-level structure and
release notes.

## 1.3.0 - 2026-12-11

### Added

- Static website and online Orange Book generated from `book/src/`, with
  client-side search, theme switching, a mobile navigation drawer, and GitHub
  Pages deployment from `main`.

## 1.2.2 - 2026-12-11

### Fixed

- Trust the mounted checkout for Git and `gh` inside the release container, so
  the GitHub Release step can read repository metadata.

## 1.2.1 - 2026-12-11

### Fixed

- Let the full-system regression read Git metadata in containers whose UID does
  not own the mounted checkout, so the release workflow can complete.

## 1.2.0 - 2026-12-11

### Changed

- Split the Orange Book into editable chapter sources under `book/src/`, with
  generated output excluded from version control.
- Renamed the lesson snapshot root from `learn/` to `course/lessons/` and made
  `course/manifest.json` the single source of lesson metadata.
- Reorganized the final kernel into `arch/`, `kernel/`, `mm/`, `fs/`,
  `selftest/`, and `user/` with repository-relative includes.
- Split `mm/vm.c` into address-space and pager modules; split syscall dispatch
  from the user runtime.
- Moved project tooling into the importable `tools/` package and host
  regressions into `tests/qemu/` with shared fixtures in `tests/fixtures/`.
- Replaced the single CI job with separate `ci`, `docs`, and `release` workflows.

### Added

- `make` entry points for checks, tests, benchmarking, book rendering, and
  previewed artifact cleanup.
- MIT source license and CC BY-SA 4.0 documentation license.
- Naming, layout, and evidence-retention rules in `CONTRIBUTING.md`.

## 1.1.0

- Unified Orange Book entry and independently maintained chapter sources.
- Verified all lessons without requiring repository history.
- Added reproducible QEMU regressions and archived clean-candidate evidence.
