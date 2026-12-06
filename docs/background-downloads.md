# Background downloads — implementation specification

## User-visible contract

A user can start a permitted download, leave VHstore, and launch a game. The transfer remains active only when the separate worker has successfully started and registered its lifecycle. The PS4 should display a system notification when the transfer completes or fails. Progress notifications are optional. In Rest Mode, the worker is expected to be suspended; it must resume after wake.

## Process model

- Main UI title ID: VHST00001.
- Resident worker title ID: VHSD00002.
- The worker is a separate PS4 process with its own lifecycle and persistent queue. A thread inside the SDL2 UI is not background execution.
- Startup is idempotent. The UI submits jobs only after a successful worker handshake.
- If worker registration, startup, or IPC is unavailable, the UI must clearly report "foreground only".
- No system partition modification, sandbox escape, or undocumented daemon injection is an acceptable shortcut.

## Persistent queue and IPC

Persistent root: `/data/VHstore/`.

- `queue.json`: job ID, authorized source, target, expected size/hash, status, retries and timestamps.
- `downloads/`: partial and verified files.
- `state/<job-id>.json`: chunk map, validators, byte counters and checkpoint.
- `worker.log`: bounded rotating log; never store credentials or authorization headers.

IPC commands: HELLO, ENQUEUE, LIST, PAUSE, RESUME, CANCEL, REORDER, GET_STATUS and SHUTDOWN. Every request has a protocol version and request ID. The worker returns an explicit result; a missing response is not success.

Writes use temp-file + fsync + atomic rename. Queue corruption must not delete downloaded files. Recover jobs independently.

## Transfer engine

1. Validate that the catalog item links to a developer-published or otherwise authorized artifact.
2. Probe HEAD or a small byte range for content length, range support, ETag and Last-Modified.
3. Check free space with a safety margin.
4. Use 8–16 MiB chunks and a bounded connection pool when the origin supports stable byte ranges. Default target: 6 connections; configurable 1–16.
5. Use one stream when Range is unsupported or unstable.
6. Persist completed chunks and retry failed chunks with bounded exponential backoff.
7. Resume only when remote identity (size and validators) still matches.
8. Verify byte count and SHA-256 when supplied. Only verified files become installable.

More connections are not automatically faster. Benchmark 1/4/6/8/12/16 per host on real hardware; cap concurrency and avoid multiple simultaneous large files by default.

## Notifications

Use the supported PS4 notification facility from the worker, not an SDL toast. Required events: completion and failure. Optional progress milestones default off. Notification symbols and delivery must be confirmed against the actual SDK/GoldHEN environment and tested on hardware. A log message is not proof that a system notification appeared.

## Lifecycle

- Closing VHstore must not stop the worker.
- Starting a foreground game must not stop the worker.
- Rest Mode and shutdown suspend/stop execution; persist state and resume after wake/GoldHEN startup.
- Network loss triggers bounded retries without discarding partial data.
- Worker updates must stage and validate the replacement before replacing the active worker.

## Required hardware acceptance tests

- Start a large authorized test file, close VHstore, launch a game, and verify bytes continue increasing.
- Verify PS4 system notifications on completion and forced failure.
- Kill/restart worker and verify byte-accurate resume.
- Disconnect/reconnect network and verify retries.
- Enter/leave Rest Mode and verify pause/resume without corruption.
- Test no-Range server, changed ETag/size, low disk space, full disk, invalid hash, cancel, pause/resume and worker rollback.
- Repeat on target firmware and GoldHEN version.

## Current implementation status

This document is a specification. The repository does not yet contain the resident worker, IPC server/client, segmented transfer engine, PS4 notification calls, or real-console test results. Do not advertise background downloading as available until those items pass the acceptance tests.
