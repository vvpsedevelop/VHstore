# VH HEN safety policy

This policy is mandatory for development, testing, and releases.

## Never do these things

- Never flash or rewrite official firmware.
- Never write to SFlash, Syscon, NOR/NAND, bootloader areas, or recovery partitions.
- Never replace files in the official system software.
- Never install a persistent boot hook or auto-start payload.
- Never run arbitrary payloads or plugins without explicit user selection and integrity checks.
- Never claim a feature is safe merely because it compiled or ran once.

## Fail-closed behavior

Execution must stop if:
- firmware detection is missing, ambiguous, or not exactly supported;
- the exploit stage reports an unexpected result;
- kernel or module validation fails;
- a required service is unavailable;
- a payload hash does not match the release manifest.

A failed check must not be bypassed automatically.

## Test discipline

1. Start with static analysis and host-side tests.
2. Test firmware detection without attempting exploitation.
3. Review all kernel writes and patch locations before runtime tests.
4. Keep every optional service disabled by default.
5. Test one feature at a time and preserve logs.
6. Do not test on the user's only console until a reproducible recovery procedure exists.

## User-facing release requirements

Every release must include:
- exact supported firmware versions;
- source commit and reproducible build information;
- SHA-256 hashes;
- a feature-by-feature test report;
- known issues and rollback/recovery instructions;
- a clear warning when a feature is experimental.

**Current state:** VH HEN is a research scaffold. There is no safe-to-install VH HEN binary yet.
