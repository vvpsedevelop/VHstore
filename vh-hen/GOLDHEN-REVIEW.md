# GoldHEN public-surface review for VH HEN

**Review date:** 2026-12-13  
**Target tracked by VH:** PS4 14.02 (research target; not hardware-validated)  
**Purpose:** map publicly documented GoldHEN capabilities to independently implemented VH components.

## Source availability and limits

The official `GoldHEN/GoldHEN` repository README states that GoldHEN's main source code is private. The public repository contains documentation and release binaries, not the HEN implementation source. A binary is not a substitute for source review and must not be relabeled or repackaged as VH. The published v2.4b18 release notes list support through firmware 11.00; they do not list 14.02. Therefore GoldHEN v2.4b18 is not evidence of a working 14.02 solution.

Public references reviewed:

- GoldHEN project and feature list: https://github.com/GoldHEN/GoldHEN
- GoldHEN v2.4b18 release notes: https://github.com/GoldHEN/GoldHEN/releases/tag/2.4b18
- Public plugin SDK (MIT): https://github.com/GoldHEN/GoldHEN_Plugins_SDK
- OpenOrbis PS4 toolchain: https://github.com/OpenOrbis/PS4-Toolchain

The public GoldHEN plugin SDK is source-available under MIT. It describes itself as a PRX hook/patch SDK and exposes interfaces for SDK commands, process information and memory operations, PRX load/unload, and patch installation/restoration. Those interfaces are useful for understanding the plugin ecosystem, but they are privileged interfaces. VH must not copy or expose them as working capabilities until its own trusted runtime, authorization model, exact-firmware ABI, and cleanup/recovery behavior have been independently validated. The SDK is not the GoldHEN HEN source.

## Publicly documented GoldHEN capability map

The following list comes from the public project README and v2.4b18 release notes. It is a feature reference, not evidence that VH implements these functions.

| GoldHEN capability | VH status | Safe implementation boundary |
|---|---|---|
| Homebrew Enabler / kernel patches | Not implemented | Requires a separately validated bootstrap and kernel runtime; no VH release claim |
| Debug Settings | Not implemented | Expose only after exact-firmware authorization and console validation |
| FTP server (2121) | Not implemented | Independent userland service; read-only first, writes opt-in |
| BinLoader (9090) | Not implemented | Arbitrary payload execution remains disabled until a reviewed loader and threat model exist |
| Klog (3232) | Not implemented | Userland diagnostics first; kernel log access requires a trusted kernel interface |
| Remote Package Install | Not implemented | Requires package validation, storage policy, and console-tested installer |
| Rest Mode support | Not implemented | Requires suspend/resume lifecycle testing on hardware |
| External HDD support | Not implemented | Requires filesystem and mount lifecycle validation |
| Plugin support | ABI draft only | VH ABI exists; no dynamic loader or PRX runtime exists |
| FPS counter / cheat menu | Not implemented | Optional modules only after plugin isolation and compatibility validation |
| Remote Play / screenshot / UART / update controls | Not implemented | Separate feature reviews; disabled by default |

## What VH already owns

The VH repository has its own fail-closed feature policy, C-compatible ABI draft, bounded manifest parsing, signature-verification policy, signed-module checks, and a host-built userland status/notification prototype. These are VH-authored foundations, not a complete HEN. The current hardware gate remains blocked.

## VH implementation sequence

1. **Freeze the VH ABI:** version negotiation, struct-size checks, stable status codes, bounded strings, and explicit capability requests.
2. **Build the userland service supervisor:** service registration, start/stop state, health reporting, timeouts, bounded resources, and deterministic cleanup. No kernel calls.
3. **Add read-only diagnostics:** runtime status and service health only; no unauthenticated state-changing routes.
4. **Add a separately reviewed FTP service:** bind policy, path allowlist, read-only default, explicit write consent, no path traversal, bounded connections, and tests.
5. **Design package handling separately:** metadata parser, signature/hash verification, storage quota and atomic staging. Do not claim installation until the console installer is independently validated.
6. **Design plugin lifecycle:** signed manifest, ABI match, capability allowlist, module isolation expectations, start/stop rollback, and audit log. Loader implementation remains blocked pending platform ABI validation.
7. **Hardware gate:** exact firmware confirmation, independently verified entry/syscall/device ABI, recovery plan, and repeated console tests before enabling any platform-dependent feature.

## Non-goals for this review

- No copying of GoldHEN release binaries or reverse-engineering them into a purported VH source tree.
- No importing of private GoldHEN implementation code.
- No enabling arbitrary BinLoader payloads, process-memory write interfaces, or kernel patch APIs from an unvalidated runtime.
- No claim of 14.02 compatibility based on an upstream project's compatibility statement.
- No instruction to install or launch the current experimental VH payload on a PS4.

## Current release decision

**VH HEN is not a launchable HEN or jailbreak.** This review does not change the existing hardware-validation block. Host-side code and documentation may continue to improve, but a successful desktop build is not console validation.


## Later community claims for firmware 14.02

A separate, non-official repository named patnawa/GoldhenPS4 publishes a GoldHEN local-host bundle and claims to route firmware 14.02 through a newer loader. Its own release notes explicitly state that the 14.00/14.02 kernel stage has not been proven on real hardware; its diagnostics also describe a 14.02 run that stops at the WebKit primitive. This is not an official GoldHEN release and is not evidence of a fully working 14.02 HEN.

VH therefore links only to the official GoldHEN release archive history in its temporary-provider panel. It does not bundle or execute the community loader, and it does not label FW 14.02 as supported. A 14.02 path may be reconsidered only after independent source review, firmware-specific validation, and repeatable physical-console tests.

Reference for the community project's own caveats: https://github.com/patnawa/GoldhenPS4/releases and https://github.com/patnawa/GoldhenPS4/blob/main/STABILITY.md.
