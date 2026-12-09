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
| Foundation | C-compatible payload ABI v1 draft | Drafted; C11 header test |
| Foundation | SHA-256 digest primitive | Implemented; known-answer tests in desktop CI |
| Foundation | Incremental SHA-256 chunk API | Implemented; host tests pass |
| Foundation | Bounded callback stream hashing adapter | Implemented; host tests pass |
| Foundation | Detached-signature policy interface | Implemented; fake-callback control-flow tests only |
| Foundation | Signed-manifest byte/trust contract | Drafted; review pending |
| Foundation | Production Ed25519 verification backend | Not implemented |
| Foundation | Production trusted-key provisioning and rotation | Not implemented |
| Foundation | Strict manifest parser and package format | Not implemented |
| Foundation | Platform filesystem reader | Not implemented |
| Foundation | Dynamic module loader | Not implemented |
| Foundation | Reproducible native build pipeline | In progress |
| Research | 14.02 exploit-chain provenance and prerequisite record | Documented; no code integrated |
| Core | VH payload ABI specification | Drafted; review pending |
| Core | 14.02 userland/kernel chain integration | Not integrated; review and independent validation required |
| Core | Homebrew Enabler runtime | Not implemented |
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
4. Review the signed-manifest contract and select a maintained, audited Ed25519 backend with a compatible license; do not write custom signature cryptography.
5. Define production key provisioning, rotation, revocation, and recovery before enabling verification in any release.
6. Add a narrowly scoped, reviewed platform byte-stream source; keep parsing, signature verification, digest validation, and policy checks bound to the same exact bytes.
7. Implement VH-authored runtime components only after prerequisites and recovery behavior are independently validated.
8. Add optional services individually, disabled by default.
9. Add plugin support only after integrity verification and crash isolation are designed.
10. Publish a release only after physical-console validation.

GoldHEN feature names are a target reference, not a promise of compatibility or feature parity.
