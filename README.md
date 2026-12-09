# VH HEN

Independent PlayStation 4 homebrew-enabler research project.

- **Website:** https://vvpsedevelop.github.io/VHstore/
- **Repository:** https://github.com/vvpsedevelop/VHstore
- **Hosting:** GitHub Pages
- **Initial research target:** PS4 firmware 14.02

## Website

The VH HEN website is the project's own control center. It includes local interface settings, a browser diagnostics page, firmware-version format checks, and a local event log. The site does not redirect to third-party jailbreak hosts or load external payloads.

## Current development status

VH HEN is a research prototype. The repository currently contains a desktop-buildable safety core and read-only browser diagnostics. It does **not** contain a working PS4 exploit chain, kernel payload, HEN runtime, or installable package.

- [VH HEN project overview](vh-hen/README.md)
- [Current implementation status](vh-hen/STATUS.md)
- [Firmware compatibility](vh-hen/COMPATIBILITY.md)
- [14.02 research record](vh-hen/RESEARCH-14.02.md)
- [Safety policy](vh-hen/SAFETY.md)
- [Feature roadmap](vh-hen/ROADMAP.md)
- [Signed module format](vh-hen/SIGNED-MANIFEST.md)
- [Desktop safety-core build and tests](vh-hen/core/README.md)
- [Browser diagnostics](vh-hen/diagnostics.html)

## Safety

A matching firmware number is not proof of exploit compatibility. Browser diagnostics are read-only and do not verify vulnerabilities. Do not test unverified payloads on a console. No persistent system modifications are performed by this website.

All future execution features must be independently implemented, fail closed on unknown conditions, and pass a documented physical-console test and recovery plan before release.
