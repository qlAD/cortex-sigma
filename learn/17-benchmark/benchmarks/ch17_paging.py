"""Compare two anonymous resident-page budgets using the same QEMU workload."""

import argparse
from contextlib import redirect_stdout
import csv
import hashlib
import math
from pathlib import Path
import platform
import statistics
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
from ch11_disk import IMAGE_SIZE, SECTOR, SWAP_START
from ch12_fs import write_expected_files
from ch13_paging import verify_paging


FIELDS = (
    "phase", "round", "budget", "elapsed_ns", "zero", "swap_in", "swap_out",
    "peak", "second_chance", "access_faults", "changed_slots",
)


def make_fixture():
    image = bytearray(IMAGE_SIZE)
    image[:SECTOR] = b"\x5a" * SECTOR
    image[SWAP_START:] = b"\xa5" * (IMAGE_SIZE - SWAP_START)
    write_expected_files(image)
    return bytes(image)


def describe(rows):
    for budget in (3, 5):
        group = [row for row in rows
                 if row["phase"] == "sample" and row["budget"] == budget]
        times = sorted(row["elapsed_ns"] / 1_000_000 for row in group)
        p95 = times[math.ceil(0.95 * len(times)) - 1]
        print(f"limit={budget} n={len(group)} "
              f"median_ms={statistics.median(times):.3f} "
              f"p95_ms={p95:.3f} min_ms={times[0]:.3f} max_ms={times[-1]:.3f} "
              f"swap_in={min(r['swap_in'] for r in group)}..{max(r['swap_in'] for r in group)} "
              f"swap_out={min(r['swap_out'] for r in group)}..{max(r['swap_out'] for r in group)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("limit3", type=Path)
    parser.add_argument("limit5", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--runs", type=int, default=10)
    parser.add_argument("--qemu", default="qemu-system-riscv64")
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs must be at least one")
    kernels = {3: args.limit3.resolve(), 5: args.limit5.resolve()}
    if not all(path.is_file() for path in kernels.values()):
        parser.error("both kernel ELF files must exist")

    args.out.mkdir(parents=True, exist_ok=False)
    initial = make_fixture()
    with (args.out / "manifest.log").open("x", encoding="utf-8") as manifest:
        source = Path(__file__).resolve().parents[1]
        print(f"source={source}", file=manifest)
        tracked = subprocess.run(["git", "-C", source, "ls-files", "--", "source"],
                                 capture_output=True, text=True)
        if tracked.returncode == 0 and tracked.stdout:
            revision = subprocess.run(["git", "-C", source, "rev-parse", "--verify", "HEAD"],
                                      capture_output=True, text=True)
            if revision.returncode == 0:
                print(f"revision={revision.stdout.strip()}", file=manifest)
                print("working tree changes:", file=manifest)
                print(subprocess.check_output(
                    ["git", "-C", source, "status", "--short", "--", "source", "tests", "benchmarks"],
                    text=True,
                ), end="", file=manifest)
        print(f"host={platform.platform()} arch={platform.machine()}", file=manifest)
        for command in ([args.qemu, "--version"], ["riscv64-linux-gnu-gcc", "--version"]):
            print(subprocess.check_output(command, text=True).splitlines()[0], file=manifest)
        print(f"fixture_sha256={hashlib.sha256(initial).hexdigest()}", file=manifest)
        print(f"warmups_per_budget=1 samples_per_budget={args.runs}", file=manifest)
        for budget, path in kernels.items():
            print(f"limit{budget}={path} sha256={hashlib.sha256(path.read_bytes()).hexdigest()}",
                  file=manifest)

    rows = []
    with tempfile.TemporaryDirectory(prefix="cortex-ch17-") as folder, \
            (args.out / "samples.csv").open("x", newline="", encoding="utf-8") as samples, \
            (args.out / "qemu.log").open("x", encoding="utf-8") as serial:
        writer = csv.DictWriter(samples, fieldnames=FIELDS)
        writer.writeheader()
        disk = Path(folder) / "disk.img"
        for index in range(args.runs + 1):
            order = (3, 5) if index % 2 == 0 else (5, 3)
            phase = "warmup" if index == 0 else "sample"
            for budget in order:
                print(f"{phase} round={index} limit={budget}", flush=True)
                print(f"=== {phase} round={index} limit={budget} ===", file=serial)
                with redirect_stdout(serial):
                    result = verify_paging(args.qemu, kernels[budget], disk, initial,
                                           budget=budget)
                row = {"phase": phase, "round": index, "budget": budget, **result}
                writer.writerow(row)
                rows.append(row)
                samples.flush()
                serial.flush()

    with (args.out / "summary.log").open("x", encoding="utf-8") as summary:
        with redirect_stdout(summary):
            describe(rows)
    print((args.out / "summary.log").read_text(), end="")


if __name__ == "__main__":
    main()
