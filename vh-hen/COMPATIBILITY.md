# Firmware compatibility

Last reviewed: 2026-12-09

## Target: PS4 system software 14.02

| Component | Publicly documented status | VH HEN status |
|---|---|---|
| WebKit userland | Slopkit implementation lists 14.00–14.02 | Research only; not integrated |
| Kernel stage | Afterglow implementation lists 9.00–14.02 | Research only; not integrated |
| Complete exploit chain | Public 14.02 browser chain is documented | Not implemented by VH |
| Homebrew Enabler payload | Separate from the exploit chain | No VH payload |
| GoldHEN feature parity | GoldHEN has a separate payload and feature set | Not implemented |

The current public exploit chart lists **Slopkit (WebKit)** and **Afterglow** for firmware 14.02. The PS4 Developer Wiki records a 14.00–14.02 WebKit implementation and Afterglow support through 14.02. This establishes that public research exists; it does **not** establish that VH has integrated or validated it.

A complete jailbreak chain and a Homebrew Enabler are separate components. A successful browser/kernel exploit does not itself provide FTP, package installation, plugins, cheats, or the other GoldHEN services.

## VH release gate for 14.02

VH HEN must not be marked compatible until all of the following are true:

- Exact firmware identification is verified on a retail console.
- Every imported component has a recorded upstream source, version, license, and SHA-256.
- The 14.02 chain and all kernel patch locations are independently reviewed.
- VH-specific code is separated from third-party code and passes static analysis.
- Failure paths stop safely; no persistent system storage or official firmware files are modified.
- Core HEN features pass repeated cold-boot, warm-boot, rest-mode, and recovery testing.
- A release candidate is tested on physical hardware by more than one independent tester.

## References

- ConsoleMods PS4 exploit chart: https://consolemods.org/wiki/PS4%3AExploit_Chart
- PS4 Developer Wiki, vulnerabilities: https://www.psdevwiki.com/ps4/Vulnerabilities
- ConsoleMods PS4 FAQ: https://consolemods.org/wiki/PS4%3AFAQ
- PS4HEN source project: https://github.com/Scene-Collective/ps4-hen
- GoldHEN project: https://github.com/GoldHEN/GoldHEN
