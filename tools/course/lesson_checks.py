"""Lesson-specific checks for the Orange Book's chapter source trees."""

import re
import sys

from .workspace import Lab


NORMAL = "assertions passed; entering idle"
THREADS = "[thread] shared address space reclaimed"
PAGING = {"FS_DEMO": 1, "PAGING_DEMO": 1, "FILE_DEMO": 0}
TOOLS = (
    ("git", "--version"), ("make", "--version"),
    ("riscv64-linux-gnu-gcc", "-dumpmachine"),
    ("riscv64-linux-gnu-gcc", "--version"),
    ("riscv64-linux-gnu-nm", "--version"),
    ("riscv64-linux-gnu-readelf", "--version"),
    ("qemu-system-riscv64", "--version"), ("gdb-multiarch", "--version"),
    (sys.executable, "--version"),
)


def require(output, *markers):
    for marker in markers:
        if marker not in output:
            raise ValueError(f"expected {marker!r}")


def ordered(output, *markers):
    for marker in markers:
        _, found, output = output.partition(marker)
        if not found:
            raise ValueError(f"out of order or missing: {marker!r}")


def reject(output, marker):
    if marker in output:
        raise ValueError(f"unexpected {marker!r}")


def check_tools(lab):
    if not (lab.source / ".gitignore").is_file() or not all(
        (lab.source / name).is_dir() for name in ("source", "tests", "benchmarks")
    ):
        raise ValueError("lesson 01 needs the starter .gitignore and source/, tests/, benchmarks/")
    versions = (lab.run(f"tool-{i}", *tool).splitlines()[0] for i, tool in enumerate(TOOLS))
    text = "\n".join(versions)
    (lab.results / "versions.log").write_text(text + "\n")
    require(text, "riscv64-linux-gnu")


def check_boot(lab):
    k = lab.build("normal", cpus=1)
    elf = lab.run("elf", "riscv64-linux-gnu-readelf", "-hW", k)
    require(elf, "RISC-V", "0x80000000")
    symbols = lab.run("symbols", "riscv64-linux-gnu-nm", k)
    boot = re.search(r"^([0-9a-f]+)\s+\w\s+boot_stage$", symbols, re.MULTILINE)
    if boot is None:
        raise ValueError("boot_stage is missing")
    lab.qemu("boot-monitor", k, "0x53324f4b", sstc=False, query=f"xp /1wx 0x{boot[1]}")


def check_uart(lab):
    k = lab.build("normal", cpus=1)
    out = lab.qemu("normal-uart", k, NORMAL, sstc=False)
    ordered(out, "Cortex-Sigma reached S-mode", NORMAL)
    reject(out, "[panic]")
    k = lab.build("panic", cpus=1, PANIC_TEST=1)
    out = lab.qemu("panic-uart", k, 'ch03 forced panic', sstc=False)
    ordered(out, "Cortex-Sigma reached S-mode", "[panic]", "ch03 forced panic")
    reject(out, NORMAL)


def check_traps(lab):
    out = lab.qemu("traps", lab.build("normal", cpus=1), NORMAL)
    ordered(out, "S-mode ecall returned", "received 3 supervisor interrupts", NORMAL)
    reject(out, "[panic]")


def check_vm(lab):
    out = lab.qemu("maps", lab.build("normal", cpus=1), NORMAL)
    ordered(out, "page reuse and zeroing passed", "Sv39 enabled; alias read/write passed", NORMAL)
    reject(out, "[panic]")
    out = lab.qemu("fault", lab.build("fault", cpus=1, VM_FAULT_TEST=1), "unexpected S-mode trap")
    ordered(out, "probing unmapped address 0", "scause=0x000000000000000d",
            "stval=0x0000000000000000", "[panic]", "unexpected S-mode trap")
    reject(out, NORMAL)


def check_user(lab):
    k = lab.build("normal", cpus=1)
    elf = lab.run("user-elf", "riscv64-linux-gnu-readelf", "-hW", k.with_name("user.elf"))
    require(elf, "RISC-V", "0x20000000")
    out = lab.qemu("user", k, "[user] exit status=0x00")
    ordered(out, "entering U-mode", "ABI v0 self-test passed", "[user] exit status=0x00")
    reject(out, "[panic]")


def check_processes(lab):
    end = "[proc] both address spaces reclaimed"
    out = lab.qemu("processes", lab.build("normal", cpus=1), end)
    ordered(out, "\nA1\n", "B1\n", "A2\n", "B2\n", "[proc] exit A status=0x00",
            "[proc] exit B status=0x00", end)
    reject(out, "[panic]")


def check_threads(lab):
    out = lab.qemu("threads", lab.build("normal", cpus=1), THREADS)
    ordered(out, "shared address space ready; refs=2", "\nA1\n", "B2\n",
            "exit A status=0x00 refs=1", "\nB3\n", "exit B status=0x00 refs=0", THREADS)
    reject(out, "[panic]")


def check_preemption(lab):
    for cpus in (1, 3):
        name = f"harts-{cpus}"
        out = lab.qemu(f"boot-{name}", lab.build(name, cpus=cpus), THREADS, cpus=cpus)
        harts = {int(hart) for hart in re.findall(r"\[smp\] hart (\d+) online in S-mode", out)}
        if harts != set(range(cpus)):
            raise ValueError(f"{cpus} hart run: got {sorted(harts)}")
        require(out, "\nA1\n", "\nB1\n", "\nA2\n", "\nB2\n",
                "exit A status=0x00", "exit B status=0x00")
        reject(out, "[panic]")


def check_locks(lab):
    out = lab.qemu("mutex", lab.build("normal"), THREADS, cpus=3)
    ordered(out, "atomic and spinlock counters match", "[mutex] acquired A", "[mutex] blocked B",
            "[mutex] handoff A -> B", "B woke with ownership and read 42", THREADS)
    require(out, "exit A status=0x00", "exit B status=0x00")
    reject(out, "[panic]")


def check_disk(lab):
    lab.python("disk", "tests/ch11_disk.py", lab.build("disk"))


def check_filesystem(lab):
    lab.python("filesystem", "tests/ch12_fs.py", lab.build("filesystem", FS_DEMO=1))


def check_swap(lab):
    kernels = [lab.build(name, **PAGING, PAGING_FAULT_TEST=fault)
               for fault, name in enumerate(("paging", "guard", "nx"))]
    lab.python("swap", "tests/ch13_paging.py", *kernels)


def check_file_abi(lab):
    pageable = lab.build("pageable", FS_DEMO=1, FILE_DEMO=1, PAGING_DEMO=1)
    pinned = lab.build("pinned", FS_DEMO=1, FILE_DEMO=1, PAGING_DEMO=0)
    lab.python("file-abi", "tests/ch14_files.py", pageable, "--pinned-kernel", pinned)


def check_shell(lab):
    k = lab.build("shell", app=True, FS_DEMO=1, SHELL_DEMO=1, FILE_DEMO=0, PAGING_DEMO=0)
    app = k.with_name("shell-app.elf")
    lab.run("app-elf", "riscv64-linux-gnu-readelf", "-h", "-lW", app)
    lab.python("shell", "tests/ch15_shell.py", app, "--kernel", k)


def check_integration(lab):
    lab.run("integration", "bash", "tests/ch16_demo.sh", lab.results / "regression", timeout=300)


def check_benchmark(lab):
    kernels = [lab.build(f"limit-{budget}", **PAGING, SHELL_DEMO=0, PAGING_FAULT_TEST=0,
                         ANON_LIMIT=budget) for budget in (3, 5)]
    lab.python("benchmark", "benchmarks/ch17_paging.py", *kernels,
               "--out", lab.results / "samples", "--runs", "1")


CHECKS = {
    "setup": check_tools,
    "boot": check_boot,
    "uart": check_uart,
    "traps": check_traps,
    "sv39": check_vm,
    "user-mode": check_user,
    "processes": check_processes,
    "threads": check_threads,
    "preemption": check_preemption,
    "locks": check_locks,
    "virtio": check_disk,
    "filesystem": check_filesystem,
    "swap": check_swap,
    "file-abi": check_file_abi,
    "disk-elf": check_shell,
    "integration": check_integration,
    "benchmark": check_benchmark,
    "architecture": check_shell,
}
