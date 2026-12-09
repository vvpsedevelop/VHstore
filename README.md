# VH MODS

Minimal PS4 browser launcher hosted on GitHub Pages.

- Site: https://vvpsedevelop.github.io/VHstore/
- Repository: https://github.com/vvpsedevelop/VHstore
- Hosting: GitHub Pages (no Vercel)

## GoldHEN launch

1. Open VH MODS in the PS4 browser.
2. Select **JAILBREAK**. The link opens the GoldHEN Local Host 1.0.7 firmware router directly:
   https://patnawa.github.io/GoldhenPS4/g2all/
3. On the first online visit, wait for the host to report that the Offline Cache has been updated.
4. Close and reopen the PS4 browser when the host asks. Then open the host again and follow its on-screen firmware route.

The host contains a 14.02 route, but its 14.00/14.02 kernel stage is not confirmed on physical hardware by the host maintainer. The console's result must not be assumed from a website animation or redirect.

## Downloads

The public site currently has no published VH MODS theme PKG download. The theme build workflow creates a GitHub Actions artifact for inspection; it is not a verified PS4 install package. Do not publish it as a working installer until installation has been confirmed on a real console.

GoldHEN loader source and release notes:
https://github.com/patnawa/GoldhenPS4/releases

Official GoldHEN project:
https://github.com/GoldHEN/GoldHEN

## VH HEN research

VH HEN is a separate research scaffold targeting PS4 firmware 14.02. It is **not an installable jailbreak or payload**.

- [VH HEN project](vh-hen/README.md)
- [Firmware compatibility](vh-hen/COMPATIBILITY.md)
- [14.02 research record](vh-hen/RESEARCH-14.02.md)
- [Safety policy](vh-hen/SAFETY.md)
- [Feature roadmap](vh-hen/ROADMAP.md)
- [Desktop safety-core build and tests](vh-hen/core/README.md)
- [Browser diagnostics](vh-hen/diagnostics.html)
