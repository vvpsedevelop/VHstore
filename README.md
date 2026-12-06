# VHstore

VHstore is a native PS4 homebrew store interface for GoldHEN, built with the OpenOrbis PS4 toolchain.

## Project status

The repository currently contains the earlier SDL2 application shell, controller navigation, VH visual identity, a versioned catalog and a GitHub Actions PKG build attempt. NULL_store (GPL-3.0) is now recorded as the upstream technical basis for the planned native storefront migration; see [UPSTREAM.md](UPSTREAM.md) and [the migration checklist](docs/nullstore-migration.md). The upstream renderer, queue, installer and resident-worker code have not yet been transplanted in this commit. The current UI remains a prototype and the build has not been verified on a real PS4.

The catalog is populated from developer-owned release pages for homebrew, freeware, public-domain projects and content with documented redistribution permission. NULL_store is the upstream codebase reference under GPL-3.0; its third-party game catalogue is not a blanket license for external game files. NULL_store itself describes its catalogue as listings from third-party torrent sites and states that it does not host the files; public availability and a disclaimer do not establish authorization to copy or redistribute a game. VHstore may import factual metadata for discovery, but enables a download only when the developer source and permission basis can be verified. Unverified entries remain disabled.

## VHstore Web Catalog

A read-only browser version is available at [vhpsedevelop.github.io/VHstore](https://vvpsedevelop.github.io/VHstore/). It uses the same catalog JSON as the PS4 and PC clients, supports search and category filters, and links to official project pages. It has no download or installation controls. The site is deployed through [GitHub Pages](https://github.com/vvpsedevelop/VHstore/actions/workflows/deploy-web.yml).

## VHstore Desktop (PC companion)

A Windows desktop companion is available in `desktop/`. It displays the shared catalog, discovers a PS4 on the same local network, pairs with a one-time code, and sends a selected catalog ID to the console. The intended flow is PC selection → Start on PS4 → console downloads directly from its own validated source; the PC does not relay the file.

Builds are published by the separate **Build VHstore Desktop** GitHub Actions workflow as the `VHstore-Desktop-Windows` artifact. Source-run instructions are in [desktop/README.md](desktop/README.md).

**Important:** the PC client is implemented, but the PS4 LAN discovery responder, pairing/API receiver, and background transfer worker are not implemented yet. The PC cannot currently enqueue a real console download. The protocol and security requirements are documented in [docs/pc-companion-protocol.md](docs/pc-companion-protocol.md). Do not treat a release-page URL as a direct downloadable package.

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
