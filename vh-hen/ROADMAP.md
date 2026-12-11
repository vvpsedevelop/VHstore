# VH HEN roadmap

Statuses are deliberately conservative. "Planned" does not mean implemented.

| Area | Feature | Status |
|---|---|---|
| Foundation | Safety policy and project structure | Documented |
| Foundation | Browser diagnostics page | Implemented; host tests pass |
| Foundation | C++ firmware parser and exact target gate | Implemented; desktop CI |
| Foundation | Central feature catalog and fail-closed policy | Implemented; desktop CI |
| Foundation | Runtime lifecycle state machine | Implemented; desktop CI |
| Foundation | Module manifest metadata validator | Implemented; desktop CI |
| Foundation | Bounded fixed-order VH-MANIFEST/1 parser | Implemented; strict rejection tests in CI |
| Foundation | C-compatible payload ABI v1 draft | Drafted; C11 header test |
| Foundation | SHA-256 digest and bounded stream hashing | Implemented; desktop CI |
| Foundation | Detached-signature policy interface | Implemented; fail-closed tests |
| Foundation | In-memory signing-key disable/revocation gates | Implemented; policy tests in CI |
| Foundation | OpenSSL EVP Ed25519 host verifier | Implemented; real sign/verify/tamper tests in CI |
| Foundation | Verify exact signed bytes before parsing manifest | Implemented; integration tests in CI |
| Foundation | Verify module digest, firmware, ABI and local review policy | Implemented; host integration tests in CI |
| Foundation | Bounded streaming signed-module verification | Implemented; callback, size-limit and failure tests in CI |
| Foundation | Signed-manifest byte/trust contract | Drafted; review pending |
| Foundation | Production trusted-key provisioning, rotation, revocation | Not implemented |
| Foundation | Signed package envelope and key/signature transport | Not implemented |
| Foundation | Strict fixed-order manifest parser | Implemented; CI |
| Foundation | Signed package container/envelope and package reader | Not implemented |
| Foundation | PS4 Ed25519 backend | Not implemented |
| Foundation | Platform filesystem reader | Not implemented |
| Foundation | Dynamic module loader | Not implemented |
| Foundation | Reproducible host payload build | Double-build byte comparison added in CI; PS4 toolchain and hardware validation pending |
| Research | 14.02 exploit-chain provenance and prerequisite record | Documented; no code integrated |
| Core | VH payload ABI specification | Drafted; review pending |
| Core | 14.02 userland/kernel chain integration | Not integrated; review and independent validation required |
| Core | VH-authored userland bootstrap and status service | v0.1.2-alpha source/build; hardware validation pending |
| Runtime | Loopback PS4 notification command | Implemented in source; host parser tests and hardware validation pending |
| UI | Runtime-served VH HEN local manager | Implemented in 0.1.2-alpha; shared host-tested HTTP response framing (dynamic lengths, empty bodies, partial writes, EINTR and failure cases; ASan/UBSan CI pass); physical browser validation blocked by unverified PS4 ABI and missing integrated chain |
| Core | Complete Homebrew Enabler runtime | Not implemented |
| System | Debug Settings | Not implemented |
| Storage | External HDD support | Not implemented |
| Storage | Remote Package Install | Not implemented |
| Network | FTP server | Not implemented |
| Network | BinLoader | Not implemented |
| Network | Klog service | Not implemented |
| Runtime | Rest Mode support | Not implemented |
| Runtime | Remote Play enablement | Not implemented |
| Runtime | Screenshot behavior options | Not implemented |
| Plugins | Plugin loader and SDK | Not implemented |
| UI | VH Manager | Not implemented |
| Extras | Cheat menu and FPS counter | Not implemented |

## Development order

1. Maintain reproducible host-side builds and automated tests.
2. Complete source and license review for the 14.02 exploit-chain research record.
3. Review and freeze the C-compatible VH payload ABI v1 draft.
4. Define production key provisioning, rotation, revocation, and recovery before
   any release verification is enabled.
5. Specify and review a signed package envelope and key-ID/signature transport.
6. Add a narrowly scoped, reviewed platform byte-stream source.
7. Validate any platform cryptographic backend and ABI independently; desktop
   OpenSSL tests do not establish PS4 compatibility.
8. Implement VH-authored runtime components only after prerequisites and
   recovery behavior are independently validated.
9. Add optional services individually, disabled by default.
10. Publish a release only after physical-console validation.

The project uses its own VH HEN naming and feature definitions. Compatibility and feature parity are not implied by planned items.
