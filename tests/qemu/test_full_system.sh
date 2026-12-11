#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    printf 'usage: bash tests/qemu/test_full_system.sh NEW_EVIDENCE_DIR\n' >&2
    exit 2
fi

cd -- "$(dirname -- "$0")/../.."
mkdir -p -- "$(dirname -- "$1")"
mkdir -- "$1"
logs=$(realpath -- "$1")
mkdir -p build
work=$(mktemp -d "$PWD/build/system-XXXXXX")
export PYTHONDONTWRITEBYTECODE=1

# Containers often run as a UID that does not own the mounted checkout.
repo_git() {
    git -c safe.directory="$PWD" "$@"
}

{
    printf 'revision=%s\n' "$(repo_git rev-parse HEAD)"
    printf 'workdir=%s\n' "$work"
    printf 'working tree changes in source/tests:\n'
    repo_git status --short -- source tests
    riscv64-linux-gnu-gcc --version | sed -n '1p'
    qemu-system-riscv64 --version | sed -n '1p'
    gdb-multiarch --version | sed -n '1p'
    python3 --version
} > "$logs/manifest.log"

capture() {
    local name=$1
    shift
    printf '[system] %s\n' "$name"
    if ! "$@" > "$logs/$name.log" 2>&1; then
        tail -n 35 "$logs/$name.log" >&2
        printf 'failed: %s\n' "$logs/$name.log" >&2
        return 1
    fi
}

build() {
    local name=$1
    shift
    printf 'build.%s=CPUS=3 %s\n' "$name" "$*" >> "$logs/manifest.log"
    if [[ $name == shell ]]; then
        capture "build-$name" make -C source "BUILD=$work/$name" CPUS=3 "$@" all disk-app
    else
        capture "build-$name" make -C source "BUILD=$work/$name" CPUS=3 "$@" all
    fi
}

build disk FS_DEMO=0 FILE_DEMO=0 PAGING_DEMO=0
build fs FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0
build paging FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1
build guard FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1 PAGING_FAULT_TEST=1
build nx FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1 PAGING_FAULT_TEST=2
build file FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=1
build pinned FS_DEMO=1 FILE_DEMO=1 PAGING_DEMO=0
build shell SHELL_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0

capture app-elf riscv64-linux-gnu-readelf -h -lW "$work/shell/disk-app.elf"
sha256sum "$work"/*/kernel.elf "$work/shell/disk-app.elf" >> "$logs/manifest.log"

capture disk python3 -B -m tests.qemu.test_disk "$work/disk/kernel.elf"
capture fs python3 -B -m tests.qemu.test_filesystem "$work/fs/kernel.elf"
capture paging python3 -B -m tests.qemu.test_paging "$work/paging/kernel.elf" \
    "$work/guard/kernel.elf" "$work/nx/kernel.elf"
capture file-abi python3 -B -m tests.qemu.test_file_abi "$work/file/kernel.elf" \
    --pinned-kernel "$work/pinned/kernel.elf"
capture shell python3 -B -m tests.qemu.test_shell "$work/shell/disk-app.elf" \
    --kernel "$work/shell/kernel.elf"

grep -Fx '[host] disk regression passed' "$logs/disk.log" >/dev/null
grep -Fx '[host] filesystem regression passed' "$logs/fs.log" >/dev/null
grep -Fx '[host] paging regression passed' "$logs/paging.log" >/dev/null
grep -Fx '[host] file ABI regression passed' "$logs/file-abi.log" >/dev/null
grep -Fx '[host] Shell and disk ELF regression passed' "$logs/shell.log" >/dev/null
for marker in '[smp] hart 2 online in S-mode' '[sync] atomic and spinlock counters match' \
              '[mutex] blocked B' '[mutex] handoff A -> B' \
              '[user] B woke with ownership and read 42' \
              '[thread] shared address space reclaimed'; do
    grep -Fx "$marker" "$logs/fs.log" >/dev/null
done

printf '[system] five QEMU host regressions passed; record GDB separately\n' \
    | tee "$logs/summary.log"
printf 'evidence: %s\n' "$logs"
