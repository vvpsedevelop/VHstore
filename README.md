# VHstore

VHstore is a native PS4 homebrew store interface for GoldHEN, built with the OpenOrbis PS4 toolchain.

## Project status

The repository currently contains the earlier SDL2 application shell, controller navigation, VH visual identity, a versioned catalog and a GitHub Actions PKG build attempt. NULL_store (GPL-3.0) is now recorded as the upstream technical basis for the planned native storefront migration; see [UPSTREAM.md](UPSTREAM.md) and [the migration checklist](docs/nullstore-migration.md). The upstream renderer, queue, installer and resident-worker code have not yet been transplanted in this commit. The current UI remains a prototype and the build has not been verified on a real PS4.

The catalog is populated from developer-owned release pages for homebrew, freeware, public-domain projects and content with documented redistribution permission. NULL_store is the upstream codebase reference under GPL-3.0; its third-party game catalogue is not a blanket license for external game files. NULL_store itself describes its catalogue as listings from third-party torrent sites and states that it does not host the files; public availability and a disclaimer do not establish authorization to copy or redistribute a game. VHstore may import factual metadata for discovery, but enables a download only when the developer source and permission basis can be verified. Unverified entries remain disabled.

## Background downloads

The target behavior is a separate resident worker that owns the download queue, continues after VHstore closes and reports completion through PS4 system notifications. The design uses resumable HTTP Range chunks and adaptive concurrency (initial target: 6 connections, configurable 1–16). Rest Mode is treated as suspension.

**Background downloading is not implemented yet.** The resident worker, IPC, transfer engine, notification calls and real-console tests remain outstanding. The app must display foreground-only mode until the worker is verified.

See `docs/background-downloads.md`.

## Catalog policy

VHstore indexes homebrew, freeware, public-domain software and content whose authors have authorized redistribution. Each binary is linked from its developer's release page unless redistribution permission is explicitly documented. A disclaimer does not grant redistribution rights. VHstore does not claim that every third-party link is lawful or authorized merely because it is publicly accessible.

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

VHstore is an independent derivative project in development. NULL_store and its contributors are credited in [UPSTREAM.md](UPSTREAM.md). VHstore is not affiliated with Sony or GoldHEN.
