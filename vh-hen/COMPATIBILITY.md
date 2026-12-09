# Firmware compatibility

Last reviewed: 2026-12-09

## Target: PS4 system software 14.02

| Component | Publicly documented status | VH HEN status |
|---|---|---|
| WebKit entry point | Listed for 14.02 | Not implemented |
| Afterglow kernel stage | Listed for 14.02 | Not implemented or validated by VH |
| HEN payload | Existing projects have version-specific support limits | No VH payload |
| GoldHEN feature parity | GoldHEN lists broad services and plugins | Not implemented |

The public exploit chart identifies **Slopkit (WebKit)** and **Afterglow** for firmware 14.02. A browser entry point alone is not a complete jailbreak; the kernel stage and payload must both work together.

The public PS4HEN v2.2.0 project README advertises support only through 12.02, while the PS4 Developer Wiki's compatibility notes list v2.2.0 through 13.00. Neither source establishes PS4HEN v2.2.0 compatibility with 14.02. VH must not simply relabel that binary as a 14.02 build.

## Release gate for 14.02

A VH HEN release must not be marked compatible until all of the following are true:

- Exact firmware detection reports 14.02 on a retail console.
- The userland and kernel stages are sourced, reviewed, and tested for 14.02.
- Kernel offsets and patch locations are verified for the exact firmware.
- Failure paths leave the console recoverable and do not write persistent system storage.
- Core HEN features pass repeated cold-boot, warm-boot, rest-mode, and recovery testing.
- A release candidate is tested on physical hardware by more than one independent tester.

## References

- ConsoleMods PS4 exploit chart: https://consolemods.org/wiki/PS4%3AExploit_Chart
- ConsoleMods PS4 getting started: https://consolemods.org/wiki/Ps4_getting_started
- PS4HEN source project: https://github.com/Scene-Collective/ps4-hen
- PS4 Developer Wiki, Homebrew Enabler: https://www.psdevwiki.com/ps4/Homebrew_Enabler
- GoldHEN feature reference: https://github.com/GoldHEN/GoldHEN
