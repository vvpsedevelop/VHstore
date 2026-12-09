# VH HEN roadmap

Statuses are deliberately conservative. "Planned" does not mean implemented.

| Area | Feature | Status |
|---|---|---|
| Foundation | Safety policy and project structure | Documented |
| Foundation | Browser diagnostics page | Implemented; host tests pass |
| Foundation | C++ firmware parser and exact target gate | Implemented; desktop CI |
| Foundation | Central feature catalog and fail-closed policy | Implemented; desktop CI |
| Foundation | Runtime lifecycle state machine | Implemented; desktop CI pending |
| Foundation | Reproducible native build pipeline | In progress |
| Research | 14.02 exploit-chain provenance and prerequisite record | Documented; no code integrated |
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
3. Define the VH payload ABI, service boundaries, and cleanup contract.
4. Implement VH-authored runtime components only after prerequisites and recovery behavior are independently validated.
5. Add optional services individually, disabled by default.
6. Add plugin support only after integrity verification and crash isolation are designed.
7. Publish a release only after physical-console validation.

GoldHEN feature names are a target reference, not a promise of compatibility or feature parity.
