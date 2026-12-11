# Test fixtures

This directory contains reusable host-side builders and constants for disposable
raw disk images. Fixtures must never open a caller-supplied system disk, and QEMU
regressions must create a fresh image unless a test explicitly verifies reboot
persistence.
