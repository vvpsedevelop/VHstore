# VH HEN

VH HEN is an independent homebrew-enabler research project for PlayStation 4. The initial target is firmware **14.02**.

> **Development status: safe browser diagnostics + host-buildable C++ policy and lifecycle core. No installable VH HEN payload or PKG is published.**

This repository does not currently contain a working VH HEN jailbreak payload, kernel exploit implementation, or firmware installer. Do not install files from this project on a console.

## Current deliverables

- [VH HEN Diagnostics](diagnostics.html): read-only browser and firmware checks. No exploit execution, package installation, kernel patching, or persistent console writes.
- [VH HEN Runtime 0.1.2-alpha](runtime/v0.1/README.md): first VH-authored raw PS4 userland payload component, with a UID check, system notification, and loopback HTTP manager/status service on port 9021. It has host-tested request parsing and response framing, but its PS4 syscall ABI and notification device layout are unverified. It is not a complete HEN and has not been tested on physical hardware.
- [VH HEN safety core](core/README.md): desktop-buildable C++ policy and verification library; not a PS4 binary.
- [Current implementation status](STATUS.md): implemented components, missing runtime pieces, and release blockers.
- [14.02 research record](RESEARCH-14.02.md): pinned public research references, provenance, license boundaries, and validation requirements.

User-agent detection is best-effort; verify firmware in **Settings → System → System Information**.

## Project rules

1. Firmware-specific code must be gated by an exact, verified firmware check.
2. Unknown firmware, unknown hardware state, failed validation, or missing prerequisites must stop execution (fail closed).
3. No writes to SFlash, Syscon, NOR/NAND, recovery partitions, or official firmware files.
4. No persistent boot modifications or automatic execution at startup.
5. No unreviewed third-party payloads or plugins are loaded automatically.
6. Every feature must have a test plan and a documented recovery path before release.
7. A successful compile is not proof of console compatibility. A release requires testing on physical hardware.

## Firmware 14.02 research

Public research documents Wobkot as a PS4 WebKit userland project and Afterglow as a kernel-stage project supporting 14.02. They are not integrated into VH. Their source, license, firmware-specific behavior, and failure modes require review before any future use. An exploit chain and a HEN payload are separate components.

See [COMPATIBILITY.md](COMPATIBILITY.md) and [RESEARCH-14.02.md](RESEARCH-14.02.md) before making any compatibility claim.

## Planned architecture

- **VH Loader** — exact version and prerequisite checks.
- **VH Core** — independently developed HEN payload and narrowly scoped runtime changes.
- **VH Services** — individually opt-in services such as FTP, package installation, and logging.
- **VH Plugins** — explicit allow-list, integrity checks, and per-plugin opt-in.
- **VH Manager** — settings and status UI; never reports success unless the underlying service confirms it.

## Build and release policy

No PKG should be generated or advertised as installable until the payload source, build toolchain, static checks, and physical-console test matrix are in place.

## Safety

Read [SAFETY.md](SAFETY.md) before testing. Keep the console on its current firmware; do not update or downgrade as part of this project.
