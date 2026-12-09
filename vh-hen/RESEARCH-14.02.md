# VH HEN firmware research record

**Target:** PlayStation 4 firmware 14.02  
**Record status:** preliminary references only; not validated or integrated  
**Last reviewed:** 2026-12-09

This record separates publicly described research components from the VH HEN implementation. A userland entry point, a kernel exploit stage, and a Homebrew Enabler payload are different components; the presence of one does not prove the others are available or compatible as a complete chain.

| Component | Public reference | Role described in public research | VH integration status |
|---|---|---|---|
| Slopkit | https://github.com/2much4u/Slopkit | WebKit/userland research for selected firmware | Not integrated; prerequisites and license review pending |
| Afterglow | https://github.com/ps5-payload-dev/afterglow | Kernel-stage research reference for selected firmware | Not integrated; prerequisites and license review pending |

## Validation checklist

- [ ] Confirm exact console firmware in Settings → System → System Information.
- [ ] Verify upstream repository ownership, commit history, release state, and license.
- [ ] Pin exact commit IDs; do not build from a moving branch.
- [ ] Read the full source and document required browser/kernel conditions.
- [ ] Independently verify firmware coverage and known failure modes.
- [ ] Confirm the userland-to-kernel handoff is actually compatible; do not infer this from separate project descriptions.
- [ ] Review memory safety, cleanup behavior, and failure recovery.
- [ ] Keep all tests non-persistent and avoid writes to system storage.
- [ ] Require physical-console testing before making a compatibility claim.

No upstream code is copied into this repository by this record. Links are research leads, not endorsements or proof of safety.
