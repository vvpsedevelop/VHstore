# Firmware compatibility

Last reviewed: 2026-12-09

## Target: PS4 system software 14.02

| Component | Public research status | VH HEN status |
|---|---|---|
| WebKit userland | Wobkot upstream README lists PS4 9.00–14.02 | Research only; not integrated |
| Kernel stage | Afterglow upstream README lists PS4 12.00–14.02, including 14.02 | Research only; not integrated |
| Combined browser-to-kernel chain | Public Wobkot + Afterglow host documents a 14.02 route | Not implemented or validated by VH |
| Homebrew Enabler payload | Separate from the exploit chain | No VH payload |
| GoldHEN feature parity | GoldHEN is a separate payload and service set | Not implemented |

These are statements about upstream documentation, not a VH compatibility claim. Afterglow's README reports a successful 14.02 hardware test by its maintainer; VH has not independently reproduced that result. Kernel exploitation can crash or hang a console. Do not run unreviewed binaries or assume a failed attempt is harmless.

## Source and license boundary

- Wobkot: MIT, pinned research commit recorded in [RESEARCH-14.02.md](RESEARCH-14.02.md).
- Afterglow web: AGPL-3.0-or-later, pinned research commit recorded in [RESEARCH-14.02.md](RESEARCH-14.02.md).
- Slopkit-derived files inside Afterglow have a separate unresolved licensing status. They are excluded from VH imports until clarified.
- A HEN payload is not the same thing as an exploit chain. Any future payload dependency must be pinned and license-reviewed separately.

## VH release gate for 14.02

VH HEN must not be marked compatible until all of the following are true:

- Exact firmware identification is verified on a retail console.
- Every imported component has a recorded upstream source, immutable commit, license, and cryptographic hash.
- The complete 14.02 chain and kernel patch locations are independently reviewed.
- VH-specific code is separated from third-party code and passes static analysis.
- Failure paths stop safely; no persistent system storage or official firmware files are modified.
- Core HEN features pass repeated cold-boot, warm-boot, rest-mode, and recovery testing.
- A release candidate is tested on physical hardware by more than one independent tester.

## References

- [Wobkot](https://github.com/ufm42/wobkot)
- [Afterglow web](https://github.com/well0nez/afterglow-web)
- [Combined Wobkot + Afterglow research host](https://github.com/odiecay/pwn)
- [ConsoleMods PS4 exploit chart](https://consolemods.org/wiki/PS4%3AExploit_Chart)
- [PS4 Developer Wiki, vulnerabilities](https://www.psdevwiki.com/ps4/Vulnerabilities)
- [GoldHEN](https://github.com/GoldHEN/GoldHEN)
- [PS4-HEN](https://github.com/Scene-Collective/ps4-hen)
