# VH HEN roadmap

Statuses are deliberately conservative. "Planned" does not mean implemented.

| Area | Feature | Status |
|---|---|---|
| Foundation | Safety policy and project structure | Documented |
| Foundation | Browser diagnostics page | Implemented; host tests pass |
| Foundation | C++ firmware parser and exact target gate | Implemented; desktop CI |
| Foundation | Central feature catalog and fail-closed policy | Implemented; desktop CI pending |
| Foundation | Reproducible native build pipeline | In progress |
| Research | 14.02 exploit-chain provenance and prerequisite record | In progress; no code integrated |
| Core | 14.02 userland/kernel chain integration | Not integrated; research and independent validation required |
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
2. Establish a reviewed 14.02 exploit-chain research record, including source provenance, licenses, prerequisites, and known limitations.
3. Validate prerequisites without writing to persistent system storage.
4. Implement a minimal, reversible proof-of-concept only after the chain is independently validated.
5. Add core HEN behavior and test stability.
6. Add optional services individually, disabled by default.
7. Add plugin support only after integrity verification and crash isolation are designed.
8. Publish a release only after physical-console validation.

GoldHEN feature names are a target reference, not a promise of compatibility or feature parity.
