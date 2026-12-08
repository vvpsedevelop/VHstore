# VH MODS

VH MODS is a static PS4 service dashboard targeted at firmware 14.02.

## First release

- Responsive dark dashboard for desktop and PS4 browser layouts.
- External link to a community loader project that documents firmware 14.02 support.
- GoldHEN feature reference: Homebrew Enabler, Debug Settings, Remote Package Install, FTP, external HDD and plugins.
- Manual PKG compatibility and license diagnostics. It does not alter licenses, decrypt games or remove DRM locks.
- Local UI preferences and a browser-local administrator gate.
- Manual success confirmation before displaying "VH MODS installed! · Приятной игры!".

## Important limitations

A static website cannot reliably inspect PS4 kernel state, confirm that GoldHEN is active, call private GoldHEN settings APIs, scan installed PKG files, or change game licenses. The loader opens separately; the user must verify success on the console and confirm it in the dashboard.

The administrator code is stored as a hash in the current browser's localStorage. This is only a convenience lock, not security: it can be bypassed or reset. Do not use it to protect paid services, customer information, payment data, or private secrets. A production store needs server-side authentication and role-based authorization. No password is embedded in this public repository.

## Deploy with GitHub Pages

The workflow at .github/workflows/pages.yml deploys the repository root to GitHub Pages after a push to main. In GitHub, set Settings → Pages → Build and deployment → Source: GitHub Actions if Pages is not already configured.

## References

- GoldHEN source and release notes: https://github.com/GoldHEN/GoldHEN
- Community FW 14.02 loader project: https://github.com/patnawa/GoldhenPS4

GoldHEN is a separate project. VH MODS is an independent interface and does not claim authorship of GoldHEN or third-party loaders.
