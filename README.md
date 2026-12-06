# VHstore

VHstore is a native PS4 homebrew store interface for GoldHEN, built with the OpenOrbis PS4 toolchain.

## Project status

This repository starts with the native SDL2 application shell, controller navigation, visual identity, catalog schema, and a GitHub Actions PKG build. It is a foundation, not a finished downloader yet.

## Legal catalog policy

VHstore indexes homebrew, freeware, public-domain software, and content whose authors have authorized redistribution. It does not mirror commercial game packages or copy third-party download links without permission. Each catalog entry must identify its publisher/source and license or redistribution permission.

## Build

Push to `main` or run **Actions → Build VHstore PKG**. The workflow installs OpenOrbis and builds a PS4 `.pkg` artifact.

The package uses Title ID `VHST00001`. Install only on a PS4 compatible with the package and your GoldHEN setup.

## Controls

- D-pad / left stick: move selection
- Cross: open selected section
- Circle: go back
- Options: open settings
- PS button: system menu

## Structure

- `src/main.c` — SDL2 native PS4 UI shell
- `catalog/catalog.json` — versioned catalog schema and starter entries
- `assets/logo.svg` — VH visual identity
- `.github/workflows/build.yml` — automated PKG build

## Credits

VHstore is an independent project. It is not affiliated with Jobee'sLair, Sony, or GoldHEN.