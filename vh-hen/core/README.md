# VH HEN safety core

This is a **host-buildable policy library**, not a PS4 payload or jailbreak.

## Implemented policy layer

- strict firmware version parsing and exact initial-target matching for firmware 14.02;
- a central feature catalog with fail-closed handling for unknown feature identifiers;
- runtime features disabled by default and persistent writes blocked without separate consent;
- a pure runtime lifecycle state machine;
- module metadata validation for identifiers, versions, digest format, firmware range, ABI, capabilities, review state, and auto-start prohibition;
- a bounded fixed-order `VH-MANIFEST/1` parser (1024-byte limit, strict LF format, duplicate/reordered/unknown-field rejection, canonical decimal integers);
- a draft C-compatible payload ABI and C11 header smoke test;
- incremental SHA-256 with bounded memory and standard known-answer tests;
- bounded callback stream hashing with a fixed 4 KiB maximum buffer and byte limit;
- detached-signature policy with a trusted-key allowlist, explicit enabled/revoked states, and fail-closed rejection;
- optional real Ed25519 verification through OpenSSL EVP when OpenSSL Crypto is found;
- a signed-manifest pipeline that verifies the exact raw bytes before parsing those same bytes, with size bounds and fail-closed outcomes;
- a caller-buffer signed-module verifier that checks the signed manifest, module SHA-256, firmware range, ABI, and a separately supplied local-review decision;
- a streaming signed-module verifier using a fixed 4 KiB maximum buffer, caller-provided read callback, and hard byte limit.

## Manifest parser boundary

`parse_module_manifest` accepts a caller-owned byte view and returns string-view fields into that same buffer. The buffer must remain alive while those views are used. It parses metadata only; it does not verify a signature, read files, establish signer/reviewer trust, validate module semantics, or execute code. Any future verifier and parser caller must use the same exact byte sequence. See [the signed-manifest contract](../SIGNED-MANIFEST.md).

## Signed-manifest pipeline

`verify_and_parse_signed_manifest` rejects input over 1024 bytes, verifies the detached signature against the exact caller-supplied byte sequence and trusted-key allowlist, and only then parses that same byte sequence. A failed signature never reaches the parser. The returned parsed fields borrow the original input buffer. This function does not load packages, hash module binaries, authorize execution, or establish a production key store. Its integration tests use a test verifier; the OpenSSL test also exercises a real Ed25519 signature over a valid manifest.

## Signed module verification

`verify_signed_module_bytes` composes the signature/parser pipeline with the metadata policy and SHA-256 digest check. It verifies the exact manifest bytes, validates the caller-supplied module byte view against the digest in that signed manifest, checks firmware and ABI compatibility, and requires an explicit `reviewed_by_local_policy` input. That review input must come from an independent local review process; it is not read from or trusted to the manifest. The function never reads console storage, unpacks a package, maps code, or executes anything. Its CI tests include a real OpenSSL Ed25519 signature and a module-byte substitution test.

## Bounded stream verification

`verify_signed_module_stream` applies the same signed-manifest and metadata gates, then hashes module bytes through the existing callback stream adapter. The hashing buffer is capped at 4 KiB and the caller must set a hard maximum byte count. Read errors, oversize input, empty streams, invalid callback parameters, and digest mismatches fail closed. The caller owns the stream source; no path resolution or console filesystem integration is present.

## Ed25519 backend

The optional `ed25519_verify_openssl` adapter uses OpenSSL's EVP Ed25519 verification API. It accepts a 32-byte raw public key, a 64-byte detached signature, and the exact message bytes. It does not parse manifests, read files, provision keys, or execute modules.

The CI workflow installs OpenSSL development headers and runs an actual Ed25519 test using a deterministic, ephemeral test-only private seed. Tests verify a valid signature and reject a one-byte message change and a modified signature. The test seed is not a release key and must never be reused for signing releases.

OpenSSL is optional for generic host builds. If it is absent, the backend is not compiled and the signature policy rejects calls with a missing verifier. No OpenSSL library is currently integrated into a PS4 build; availability on a desktop does not establish PS4 ABI compatibility.

## Important validation boundaries

The manifest validator checks metadata only. Its signer/review booleans are policy inputs, not cryptographic proof. The SHA-256 and stream adapters process caller-supplied bytes; no filesystem reader or PS4 storage access is connected.

A valid Ed25519 signature proves that the corresponding private key signed the exact bytes. It does not prove that code is safe, reviewed, compatible, or authorized to execute. The trust-key records are caller-supplied in-memory policy data, not a persistent production key store. No production key provisioning, rotation/revocation service, release-signing process, package container/reader, PS4 crypto backend, or dynamic module loader exists.

The feature catalog and lifecycle state machine are policy only. They do not implement services, execute a payload, or communicate with a PS4.

## Build and test (desktop)

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

To require the OpenSSL backend:

```sh
cmake -S . -B build -DVH_ENABLE_OPENSSL_ED25519=ON
```

A passing desktop test validates only the host library. It does not demonstrate PS4 compatibility, validate an exploit chain, or make any feature safe to run on a console.

See [VH Payload ABI v1 draft](../ABI-V1.md). The ABI is a contract only; no loader or module entrypoint invocation exists.

## Runtime lifecycle

Runtime transition decisions expose a stable `TransitionCode` (`Allowed`, `UnknownState`, `DuplicateTransition`, `FeatureGateDenied`, `CleanupRequired`, `InvalidTransition`) in addition to the human-readable reason. Callers should branch on the code, not parse the reason string. Unknown enum values, denied gates, duplicate transitions, and unconfirmed cleanup remain fail-closed. This is policy-only code: it does not perform cleanup or activate a runtime. hardening

The pure lifecycle transition function rejects unknown enum values before evaluating transitions. This prevents invalid or forward-version state values from being treated as valid runtime states. Tests cover unknown current/requested states and require explicit cleanup confirmation before resetting a failed/stopped state. The `cleanup_confirmed` argument remains a caller assertion; this library does not perform or verify cleanup itself.
