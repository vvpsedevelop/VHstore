# VHstore architecture

## Client

- Native PS4 application for GoldHEN.
- SDL2 rendering and DualShock navigation.
- Versioned JSON catalog manifest.
- Game detail, category, search, favorites, queue, library and settings views.
- Network and download operations must run outside the render loop.

## Download pipeline

1. Resolve a catalog item to its authorized official artifact.
2. Check free space and destination.
3. Submit the job to the resident download service; the UI is only a controller and monitor.
4. Download to a temporary file with progress reporting and resumable state.
5. Use HTTP Range segmentation only when the origin advertises byte ranges and supports stable ranged responses.
6. Verify the published SHA-256 when the catalog provides one.
7. Atomically move the verified PKG into the install queue.
8. Ask the user to confirm installation through the supported GoldHEN/package installation mechanism.

## Background transfers

VHstore's target design is a separate resident worker application (title ID VHSD00002) installed and launched by the main app after GoldHEN grants the required filesystem access. The worker owns the queue and network sockets; it must not be a child thread of the SDL2 UI process.

Required behavior:
- Jobs and state survive closing VHstore, reopening it, and worker restarts.
- The worker continues while another foreground game/app is running.
- Rest mode is treated as suspension: persist state before suspension and resume/retry after wake.
- Send PS4 system notifications on completion and failure, and optionally at configurable progress milestones.
- Expose a local IPC/status interface to the main app for queue, progress, pause/resume/cancel and settings.
- The UI must show whether background mode is actually ready. If worker installation/startup fails, explicitly show in-app-only mode and never claim downloads continue after exit.
- Worker removal or update must be explicit and must not delete completed downloads or queue state.

The worker package must be staged in the system application area using a verified GoldHEN-compatible install path, then launched as a separate background process. The worker itself should remain sandboxed: it needs access to its own data directory and network, not unrestricted access to the console. A prototype that escapes the sandbox is not an acceptable shortcut. System-partition writes and daemon launch are privileged, firmware-sensitive operations and must be tested on real hardware. No system partition write, daemon launch, or notification API call is considered implemented until the corresponding code and hardware test exist.

## Speed and reliability strategy

- Start with 6 parallel HTTP range connections per file; allow a user setting from 1 to 16.
- Increase concurrency only when the host supports byte ranges and measurements show a throughput gain. Do not assume 32 connections are faster; excessive parallelism can reduce throughput or trigger server throttling.
- Use 8–16 MiB chunks, bounded worker threads, and a single-stream fallback for servers without range support.
- Resume only after validating the remote object (size and, when available, ETag/Last-Modified); discard stale segment state if the object changed.
- Write segment state atomically and checkpoint progress periodically, not on every tiny write.
- Retry transient network failures with bounded exponential backoff; never mark a partial file complete.
- Verify final byte count and SHA-256 when supplied before exposing the file as installable.
- Prefer wired Ethernet or a stable 5 GHz Wi-Fi link; the app cannot exceed the server, network, or console storage throughput.

## Compatibility

Target firmware and GoldHEN compatibility must be tested on real hardware. CI success only proves that the package was built, not that it launches on a console.
