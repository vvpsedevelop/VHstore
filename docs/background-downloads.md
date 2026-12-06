# Background downloads — implementation specification

## User-visible contract

A user can start a permitted download, leave VHstore, and launch a game. The download remains active in the background and the PS4 displays a system notification when it completes or fails. Progress notifications are optional and configurable. In Rest Mode, the worker is suspended by the console; it must resume the queue after wake rather than claiming continuous Rest Mode downloading.

## Process model

- Main UI title ID: VHST00001.
- Resident worker title ID: VHSD00002.
- The worker is a separate PS4 process registered as a system daemon and launched independently of the UI. It owns all network transfers and persistent queue state.
- On startup, VHstore checks worker health through local IPC. It may submit, pause, resume, cancel, reorder, and inspect jobs only after a successful handshake.
- Worker startup must be idempotent. Updating VHstore replaces the worker only after the new binary has been staged and validated; failed updates leave the previous worker intact.
- Worker installation requires a verified GoldHEN-compatible way to stage the worker under the system application area. The worker itself should remain sandboxed and use its own data directory plus network access; do not escape the sandbox as a shortcut. If staging or launch is unavailable, VHstore must fall back to foreground-only downloads and display that limitation.

## Persistent layout

Use a dedicated data directory, for example /data/VHstore/:

- queue.json: job IDs, source URLs, target paths, expected size/hash, status, retry count, timestamps.
- downloads/: partial and completed package files.
- state/<job-id>.json: chunk map, remote validators, byte counters, and last checkpoint.
- worker.log: bounded rotating diagnostics; never log credentials or authorization headers.

Write state to a temporary sibling file, fsync it, then rename atomically. Queue corruption must not erase package files; recover valid jobs individually and preserve unknown files.

## Transfer engine

1. Validate that the catalog entry points to an authorized artifact and that its metadata is complete.
2. Query HEAD (or a small range probe) for size, byte-range support, and ETag/Last-Modified.
3. Check free space with a safety margin before creating the job.
4. For range-capable servers, split the object into 8–16 MiB chunks and use a bounded pool. Default to 6 concurrent connections per file; expose 1–16 as a setting. Start one file at a time by default to avoid saturating the PS4 storage/network stack.
5. For servers without reliable range support, use one stream. Never concatenate chunks from a changed remote object.
6. Persist completed chunk boundaries and retry only failed chunks with bounded exponential backoff.
7. Verify total size and SHA-256 if supplied. Only then atomically rename the partial file to its final .pkg name and expose an install action.

Do not hard-code a claim such as "32 connections = fastest". Throughput is bounded by the origin server, CDN, Wi-Fi/Ethernet, PS4 CPU, and storage. Benchmark 1/4/6/8/12/16 connections on real hardware and choose the fastest stable setting per host.

## Notifications

Use the PS4 system notification facility from the resident worker, not UI toast rendering. Send:
- completion: package name and verified size;
- failure: package name and concise error category;
- optional progress milestones (default off or 50% increments).

Notification API symbols and behavior must be confirmed against the actual OpenOrbis/GoldHEN headers and tested on the target firmware before enabling the feature. Never treat a log line as proof that a system notification was delivered.

## Rest Mode and lifecycle

- Persist queue and active chunk state before the worker yields or is suspended.
- On worker restart/wake, revalidate remote object identity before resuming chunks.
- If the network is unavailable, retry with bounded backoff and preserve the partial file.
- If the user exits VHstore, the worker remains active.
- If the user shuts down the console or enters Rest Mode, the worker is not expected to execute; jobs resume after the console wakes and GoldHEN is active.
- If the worker is not ready, the UI must label downloads "foreground only".

## Required hardware acceptance tests

- Start a large authorized test file, close VHstore, launch a game, and verify bytes continue increasing.
- Verify a PS4 system notification appears on completion and on a forced failure.
- Kill/restart the worker and verify queue recovery and byte-accurate resume.
- Disconnect/reconnect network and verify bounded retries.
- Enter and leave Rest Mode; verify pause/resume and no corrupt output.
- Test a non-Range server and a server that changes ETag/size mid-transfer.
- Test low disk space, full disk, invalid hash, cancel, pause/resume, and worker upgrade rollback.
- Repeat on the target PS4 firmware/GoldHEN version; a successful CI build is not sufficient.

## Current implementation status

This document is a specification. The VHstore repository does not yet contain the resident worker, IPC protocol, segmented transfer engine, PS4 notification calls, or real-console test results. Do not advertise background downloading as available until those items pass the acceptance tests.
