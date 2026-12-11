# VH HEN safety policy

## Current release boundary

VH HEN is a research project. The current repository contains a browser diagnostics page and a desktop C++ policy library. It does not contain a PS4 exploit payload, kernel patch set, complete HEN runtime, installer, or installable PKG. A limited VH-authored userland status/notification payload source exists, but it has not been validated on PS4 hardware.

Do not install or execute project artifacts on a console unless a future release explicitly documents a tested payload, exact supported firmware, cryptographic hashes, prerequisites, recovery steps, and physical-console test results.

## Required engineering controls

- **Fail closed:** unknown firmware, malformed input, unknown feature IDs, missing prerequisites, or failed integrity checks must deny activation.
- **No persistent system modification:** never write to SFlash, Syscon, NOR/NAND, recovery partitions, or official firmware files.
- **No startup persistence:** no automatic boot hooks or persistent execution.
- **Opt-in services:** optional services remain off until individually reviewed and explicitly enabled.
- **Integrity:** future payloads and plugins require pinned hashes and provenance records before loading.
- **Reversibility:** every runtime change needs a defined cleanup path and a documented recovery procedure.
- **Hardware validation:** desktop builds and emulators do not count as physical-console validation.

## Safe testing boundary

Current diagnostics are read-only apart from a temporary browser-storage capability check that removes its test key. The desktop policy core has no console access and cannot exploit, patch, install, or modify a PS4.
