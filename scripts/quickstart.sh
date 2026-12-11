#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf '%s\n' 'Usage: bash scripts/quickstart.sh [--check | --help]' \
        'Start the interactive Cortex-Σ Shell, or check it without a terminal.'
}

case $#:${1-} in
    0:) mode=interactive ;;
    1:--check) mode=check ;;
    1:--help|1:-h) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
if [[ $repo =~ [[:space:],] ]]; then
    printf '%s\n' 'Use a checkout path with no whitespace or commas.' >&2
    exit 2
fi
if [[ $mode == interactive && ! -t 0 ]]; then
    printf '%s\n' 'Open a terminal for the Shell, or use --check.' >&2
    exit 2
fi
for tool in make python3 riscv64-linux-gnu-gcc riscv64-linux-gnu-objcopy qemu-system-riscv64; do
    if ! command -v "$tool" >/dev/null; then
        printf 'Missing %s; see the prerequisites in README.md.\n' "$tool" >&2
        exit 2
    fi
done

mkdir -p -- "$repo/build"
work=$(mktemp -d "$repo/build/quickstart-XXXXXX")
printf 'Run directory: %s\n' "$work"
build=(make --no-print-directory -C "$repo/source" "BUILD=$work"
       CPUS=3 SHELL_DEMO=1 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=0
       CROSS_COMPILE=riscv64-linux-gnu- QEMU=qemu-system-riscv64 QEMU_CPU=rv64,sstc=true)
if ! "${build[@]}" "$work/kernel.elf" disk-app >"$work/build.log" 2>&1; then
    tail -n 20 "$work/build.log" >&2
    printf 'Full build log: %s\n' "$work/build.log" >&2
    exit 1
fi

fixture=(env "PYTHONPATH=$repo" python3 -B -m tests.qemu.test_shell "$work/disk-app.elf")
if [[ $mode == check ]]; then
    exec "${fixture[@]}" --kernel "$work/kernel.elf"
fi

# The fixture uses exclusive creation. Do not let Make substitute a blank disk
# if fixture creation fails, or point at any disk supplied by the caller.
image="$work/shell.img"
"${fixture[@]}" --image "$image"
printf '%s\n' 'At cortex>, try: ls, cat readme.txt, run hello.elf.' \
    'Press Ctrl+A, then x, to exit QEMU (guest quit only stops the Shell).'
exec "${build[@]}" "DISK=$image" qemu
