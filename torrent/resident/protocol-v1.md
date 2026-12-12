# VH Torrent Service IPC v1

This document defines the controller/service boundary. It does not imply that the PRX endpoint is implemented.

## Transport

- IPv4 loopback only: 127.0.0.1.
- The service must reject non-loopback peers.
- HTTP/1.1 with connection close; maximum request line 1024 bytes, headers 4096 bytes, body 16 KiB.
- No credentials or control endpoint exposed to the LAN.

## Endpoints

- `GET /v1/status` — service version, state, active job, completed bytes, total bytes, download rate, peer count, last error.
- `GET /v1/jobs` — bounded queue snapshot.
- `POST /v1/jobs` — submit a validated torrent file path from the VHstore-owned inbox.
- `POST /v1/jobs/{id}/pause`
- `POST /v1/jobs/{id}/resume`
- `POST /v1/jobs/{id}/cancel`

## State model

`STOPPED -> STARTING -> IDLE -> QUEUED -> DOWNLOADING -> VERIFYING -> COMPLETE`

Recoverable transitions: `DOWNLOADING -> PAUSED`, `DOWNLOADING -> RETRY_WAIT`, `RETRY_WAIT -> DOWNLOADING`.

Terminal errors: `FAILED`, `CANCELLED`. Invalid transitions must be rejected.

## Persistence

Resume metadata is versioned, checksummed, written to a temporary file, fsynced, then atomically renamed. Piece completion is trusted only after rechecking the torrent's SHA-1 piece hash on recovery. Partial pieces are discarded and fetched again.

## Error semantics

- 400 malformed request or invalid state transition.
- 404 unknown job.
- 409 queue capacity or conflicting job state.
- 413 request exceeds configured bounds.
- 503 engine unavailable or service stopping.

The service must never report a job as downloading unless the torrent engine has actually opened the job and started its worker.