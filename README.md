# VHstore

VHstore is a native PS4 homebrew store interface for GoldHEN, built with the OpenOrbis PS4 toolchain.

## Project status

The repository currently contains the native SDL2 application shell, controller navigation, visual identity, catalog schema, and a GitHub Actions PKG build. Background downloading is a defined implementation target, not yet a working feature: the resident worker, queue IPC, PS4 notifications, and real-console validation still need to be implemented.

## Background downloads (planned)

The target behavior is a separate resident worker that owns the download queue. It should keep authorized downloads running after VHstore closes and while a game is open, then notify the user through PS4 system notifications. Downloads are expected to pause in Rest Mode and resume after wake. The main app must report whether the worker is actually ready; it must never show a false "background" status.

Speed strategy: adaptive HTTP Range downloads, 6 parallel connections by default (configurable 1–16), resumable chunks, bounded retries, and final integrity checks. More connections are not automatically faster; the best setting depends on the host and network.

See docs/background-downloads.md for the worker design and acceptance criteria.

## Legal catalog policy

VHstore indexes homebrew, freeware, public-domain software, and content whose authors have authorized redistribution. It does not mirror commercial game packages or copy third-party download links without permission. Each catalog entry must identify its publisher/source and license or redistribution permission.

## Build

Push to main or run Actions → Build VHstore PKG. The workflow installs OpenOrbis and builds a PS4 .pkg artifact.

The package uses Title ID VHST00001. Install only on a PS4 compatible with the package and your GoldHEN setup.

## Controls

- D-pad / left stick: move selection
- Cross: open selected section
- Circle: go back
- Options: open settings
- PS button: system menu

## Structure

- src/main.c — SDL2 native PS4 UI shell
- catalog/catalog.json — versioned catalog schema and starter entries
- assets/logo.svg — VH visual identity
- .github/workflows/build.yml — automated PKG build
- docs/background-downloads.md — resident worker and download-engine design

## Credits

VHstore is an independent project. It is not affiliated with Jobee'sLair, Sony, or GoldHEN.
