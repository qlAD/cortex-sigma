# Security policy

## Scope

Cortex-Σ is a teaching kernel that runs only under QEMU on a disposable image.
It is not a hardened production operating system. Please do not run it against
real disks, and do not expose its artifacts as a service.

The project still welcomes reports about:

- a build or test path that writes outside `build/` or opens a caller-supplied
  disk image;
- unsafe handling of untrusted course or book content by project tooling;
- a QEMU invocation that could modify host files unexpectedly.

## Reporting

Do not open a public issue for a vulnerability. Use GitHub's private security
advisory feature on the repository, or contact the maintainers listed in the
repository profile. Include the affected revision, a minimal reproduction, and
the impact you believe is possible.

## What we do not promise

No security support window is defined for lesson snapshots. Historical evidence
under `evidence/` is provided as-is and may contain outdated tool versions or
absolute paths from the machine that produced it.
