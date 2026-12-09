# VH HEN firmware research record

**Target:** PlayStation 4 firmware 14.02  
**Record status:** public research identified; not integrated into VH HEN  
**Last reviewed:** 2026-12-09

A browser userland primitive, a kernel exploit, a kernel patch set, and a Homebrew Enabler payload are separate layers. A public exploit chain does not automatically provide VH's own HEN runtime or GoldHEN feature parity.

## Public components and provenance

| Layer | Upstream | Pinned reference | License / provenance | VH status |
|---|---|---|---|---|
| WebKit userland | [ufm42/wobkot](https://github.com/ufm42/wobkot) | `728f9889e9ebf65fb2f010494fab36f10f4413e6` | Repository metadata: MIT | Research only; no source copied |
| Kernel stage | [well0nez/afterglow-web](https://github.com/well0nez/afterglow-web) | `587c00a564c4765b78ab413e400a392efdd9a780` | AGPL-3.0-or-later | Research only; no source copied |
| Combined reference host | [odiecay/pwn](https://github.com/odiecay/pwn) | Not pinned for use | Combines Wobkot + Afterglow; combined distribution includes AGPL-covered material | Not adopted |
| HEN payload | [GoldHEN](https://github.com/GoldHEN/GoldHEN) or [ps4-hen](https://github.com/Scene-Collective/ps4-hen) | Must pin a reviewed release/commit before use | Separate upstream projects and licenses | No VH payload |

### Important licensing finding

Afterglow's technical notes say its `core.js`, `mem.js`, and `int64.js` are derived from [jordyidk/slopkit](https://github.com/jordyidk/slopkit), and that Slopkit has no license file. The MIT license on Wobkot does not grant rights to those separate files. Do not copy or redistribute Slopkit-derived files until their licensing status is clarified.

Afterglow's README states that its 14.02 path was tested by its maintainer on hardware. That is an upstream maintainer report, not independent validation by VH. Its documentation also describes kernel-level failure modes, including crashes and cases requiring a cold start. Treating the chain as available does not make it risk-free.

## What this means for VH

1. We can design VH's manager, policy layer, service interfaces, and our own HEN runtime independently.
2. Reusing Wobkot or Afterglow would require pinned source, license compliance, a full source review, and a clear separation from VH-authored code.
3. The Slopkit-derived portion is excluded from import until its rights are resolved.
4. GoldHEN and ps4-hen are payload references, not source code that can be silently relabeled as VH HEN.
5. No exploit or payload binary is currently built into this repository.

## Validation checklist

- [ ] Confirm the exact console firmware in Settings → System → System Information.
- [ ] Re-fetch and review the pinned upstream commits before any future integration.
- [ ] Verify source licenses and notices file by file, including vendored dependencies.
- [ ] Review the complete userland-to-kernel handoff and all firmware-specific offsets.
- [ ] Verify payload ABI, thread model, syscall expectations, and cleanup behavior.
- [ ] Keep early testing read-only and non-persistent.
- [ ] Require physical-console testing and a documented recovery path before release.

## References

- Wobkot: https://github.com/ufm42/wobkot
- Afterglow web: https://github.com/well0nez/afterglow-web
- Afterglow technical notes: https://github.com/well0nez/afterglow-web/blob/main/TECHNICAL.md
- Combined research host: https://github.com/odiecay/pwn
- PS4 exploit chart: https://consolemods.org/wiki/PS4%3AExploit_Chart
- PS4 Developer Wiki vulnerabilities: https://www.psdevwiki.com/ps4/Vulnerabilities
