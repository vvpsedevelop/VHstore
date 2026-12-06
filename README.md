# VHstore

VHstore is a native PS4 homebrew store interface for GoldHEN, built with the OpenOrbis PS4 toolchain.

## Project status

The repository contains an early SDL2 application shell, controller navigation, visual identity, a versioned catalog and a GitHub Actions PKG build attempt. The current UI is still a prototype and the build has not yet been verified on a real PS4.

The catalog is being populated from developer-owned release pages for homebrew/freeware and authorized content. Jobee'sLair and NULL_store are used only as feature/discovery references; their third-party commercial-game links are not copied.

## Background downloads

The target behavior is a separate resident worker that owns the download queue, continues after VHstore closes and reports completion through PS4 system notifications. The design uses resumable HTTP Range chunks and adaptive concurrency (initial target: 6 connections, configurable 1–16). Rest Mode is treated as suspension.

**Background downloading is not implemented yet.** The resident worker, IPC, transfer engine, notification calls and real-console tests remain outstanding. The app must display foreground-only mode until the worker is verified.

See `docs/background-downloads.md`.

## Catalog policy

VHstore indexes homebrew, freeware, public-domain software and content whose authors have authorized redistribution. Each binary is linked from its developer's release page unless redistribution permission is explicitly documented. A disclaimer does not grant redistribution rights.

## Build

Push to main or run Actions → Build VHstore PKG. The workflow attempts to install OpenOrbis and build a PS4 .pkg artifact. A successful CI build would still need installation and runtime testing on the target console.

Title ID: `VHST00001`.

## Controls

- D-pad / left stick: move selection
- Cross: open selected section
- Circle: go back
- Options: settings

## Structure

- `src/main.c` — early SDL2 UI shell
- `catalog/catalog.json` — versioned catalog entries
- `catalog/sources.json` — source registry and import policy
- `assets/logo.svg` — VH visual identity
- `.github/workflows/build.yml` — automated PKG build attempt
- `docs/background-downloads.md` — worker design and acceptance criteria
- `docs/architecture.md` — architecture and catalog policy

VHstore is independent and is not affiliated with Jobee'sLair, NULL_store, Sony or GoldHEN.
