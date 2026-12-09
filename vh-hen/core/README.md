# VH HEN safety core

This is a **host-buildable policy library**, not a PS4 payload or jailbreak.

## Implemented policy layer

- strict firmware version parsing and exact initial-target matching for firmware 14.02;
- a central feature catalog for diagnostics, FTP, remote package install, BinLoader, Klog, plugin loading, and kernel patches;
- fail-closed handling for unknown feature identifiers;
- runtime features disabled by default;
- persistent-storage writes blocked without a separate consent flag;
- unreviewed runtime implementations remain blocked even after opt-in;
- a pure runtime lifecycle state machine with explicit stop and cleanup-confirmed reset paths;
- module metadata validation for identifiers, version strings, SHA-256 digest *format*, firmware range, ABI compatibility, known capability bits, review flag, trusted-signer flag, and prohibition of auto-start;
- a draft C-compatible payload ABI with a narrow host callback table, explicit status codes, and a C11 header smoke test;
- an incremental, fixed-buffer SHA-256 context with bounded memory, idempotent finalization, post-finalize update rejection, constant-time digest comparison, and standard known-answer tests across arbitrary chunk boundaries;
- a caller-supplied stream hashing adapter with a fixed 4 KiB maximum buffer, configurable smaller chunks, hard byte limit, explicit read-error handling, and no filesystem/path access;
- a fail-closed detached-signature policy interface that resolves signer IDs only against a caller-supplied trusted-key allowlist and rejects missing verifier backends, unknown keys, duplicate key IDs, malformed input, and failed verification.

## Important validation boundaries

The manifest validator checks metadata only. Its signer/review booleans are policy inputs, not cryptographic proof. The SHA-256 context and stream adapter hash caller-supplied chunks without buffering the complete input. The adapter accepts only a callback; it does not open files, resolve paths, or access PS4 storage. No platform filesystem reader is connected.

The detached-signature policy layer is only an integration boundary. It accepts a verifier callback and exact manifest bytes; it does not implement Ed25519, parse manifests, provision production keys, or load modules. Its unit tests use a deliberately fake callback to test control flow only. They are **not** cryptographic tests. No production verifier backend or trusted-key allowlist is shipped. See [the signed-manifest contract](../SIGNED-MANIFEST.md).

No dynamic module loader exists. The catalog and lifecycle state machine describe policy only. They do not implement any listed service, execute a payload, or communicate with a PS4.

## Build and test (desktop)

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

A passing desktop test validates only this policy library. It does not demonstrate PS4 compatibility, validate an exploit chain, or make any feature safe to run on a console.

See [VH Payload ABI v1 draft](../ABI-V1.md). The ABI is a contract only; no loader or module entrypoint invocation exists.
