# VHstore architecture

## Client
- Native PS4 application for GoldHEN.
- SDL2 rendering and DualShock navigation.
- Versioned JSON catalog with source/license metadata.
- Planned views: discovery, categories, search, game details, favorites, download queue, library and settings.
- Network and transfer work must remain outside the render loop.

## Catalog policy
- Index homebrew, freeware, public-domain projects and binaries whose redistribution is explicitly authorized.
- Prefer developer-owned release pages. Store metadata and checksums; do not mirror binaries by default.
- NULL_store is the credited GPL-3.0 technical upstream; see UPSTREAM.md. Its third-party torrent providers, debrid resolvers and bundled commercial-game torrent catalogue are excluded from VHstore.
- Each game entry needs a verifiable publisher/source, license or permission basis, platform/firmware notes, and a stable release URL.
- Covers are included only when licensed for reuse or supplied by the developer; otherwise use a neutral generated category tile.

## Download pipeline
1. Resolve catalog item to its authorized release asset.
2. Check free space and destination.
3. Submit the job to the resident worker only after a successful IPC handshake.
4. Download to a temporary file with progress reporting and resumable state.
5. Use HTTP Range segmentation only when the origin advertises byte ranges and supports stable ranged responses.
6. Verify SHA-256 when catalog provides it.
7. Atomically publish the verified package and expose an install action.
8. Ask the user to confirm installation through the supported package installation mechanism.

## Background transfers
The target design is a separate resident worker application (title ID VHSD00002). The worker owns the queue and network sockets; it must not be a child thread of the SDL2 UI process.

Required behavior:
- Jobs and state survive closing VHstore, reopening it, and worker restarts.
- The worker continues while another foreground game/app is running.
- Rest Mode is treated as suspension: persist state before suspension and resume/retry after wake.
- Send PS4 system notifications on completion and failure.
- Expose local IPC/status interface for queue, progress, pause/resume/cancel and settings.
- If worker installation/startup fails, show foreground-only mode and never claim background execution.
- No system-partition writes, sandbox escape, or undocumented daemon launch.

## Speed and reliability
- Start with 6 parallel HTTP range connections per file; allow 1–16.
- Use 8–16 MiB chunks and bounded workers; single-stream fallback.
- Resume only after validating size and available ETag/Last-Modified.
- Retry transient errors with bounded exponential backoff.
- Verify final byte count and SHA-256 when supplied.
- Benchmark concurrency on real hardware; don't assume 32 connections are faster.
- Throughput is bounded by origin/CDN, network, console CPU and storage.

## Compatibility
Target firmware and GoldHEN compatibility must be tested on real hardware. CI success proves package build only, not console runtime.
