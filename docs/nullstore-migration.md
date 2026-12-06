# NULL_store migration plan

## Upstream

- Repository: https://github.com/lastrowcritic/null-store-ps4
- Reviewed revision: `56f7f841ffdf285d3ea35fe59e9bd513acc806ce`
- License: GPL-3.0 (see `LICENSE-NULL_STORE` and `UPSTREAM.md`).

## Components identified for adaptation

| Upstream component | VHstore target | Status |
|---|---|---|
| PS4 OpenGL ES renderer and UI widgets | Native VHstore storefront | Not ported yet |
| Catalogue models, grouping and search | VHstore catalogue | Not ported yet |
| Queue persistence and transfer state | VHstore download queue | Not ported yet |
| Package installer integration | VHstore install flow | Not ported yet |
| Resident worker and IPC | VHstore background service | Design only; not ported |
| Built-in third-party torrent providers | Not included | Excluded |
| Bundled third-party game torrent snapshot | Not included | Excluded |

## Porting requirements

1. Preserve all upstream source headers and GPL-3.0 obligations.
2. Replace NULL_store product branding with VHstore branding without removing upstream author notices.
3. Keep third-party component notices and provenance files intact.
4. Remove upstream default torrent-site providers and debrid integrations from VHstore builds.
5. Accept catalogue entries only when the developer release page and license/permission basis are documented.
6. Do not treat a third-party index, public torrent, or disclaimer as redistribution permission.
7. Keep background-worker claims disabled until the worker is built and verified on actual PS4 hardware.

## Build verification

A successful GitHub Actions build is not proof of runtime compatibility. The final package must be installed and tested on the target PS4/GoldHEN version. Track CI, package installation, controller input, catalogue refresh, download resume, worker lifetime, and system notifications separately.
