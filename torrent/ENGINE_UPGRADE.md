# VH Torrent engine upgrade — implementation contract

Target: PS4 14.02 + GoldHEN. This document defines the implementation work that must be completed and tested before any feature is advertised as available.

## Direct transfer, no Debrid

The client must connect directly to BitTorrent peers and write verified pieces to the PS4 storage. No Debrid account, cloud relay, or remote download proxy is part of the design.

## Peer discovery and tracker transports

Implement in this order:

1. **Tracker tiers** — parse the full `announce-list`, preserve tier priority, and query healthy trackers concurrently with bounded timeouts.
2. **UDP trackers (BEP 15)** — implement connect/announce transactions, transaction-ID validation, compact IPv4 peer parsing, retries with exponential backoff, and strict response-size bounds.
3. **DHT (BEP 5)** — implement KRPC over UDP, transaction matching, routing buckets, bootstrap nodes, `find_node`, `get_peers`, and `announce_peer`. Validate sender IDs, node IDs, token lifetime, packet lengths, and rate limits. Do not announce the console's public address unless the user explicitly enables incoming peer connectivity.
4. **PEX (BEP 11)** — exchange peer additions/removals only with peers that negotiated the extension protocol. Bound message sizes and deduplicate peers.
5. **uTP (BEP 29)** — evaluate only after TCP peer transport is stable on the PS4 ABI. Keep TCP as a fallback.

All discovery sources feed one deduplicating peer scheduler. A failed tracker must not stop active peer transfers. Retry timers must be bounded and jittered; never busy-loop.

## Throughput and continuity

- Keep request pipelines full while respecting peer choking and per-peer limits.
- Adapt peer count and pipeline depth to measured throughput, timeout rate, and memory pressure.
- Use bounded disk buffers and flush completed, hash-verified pieces.
- Resume only from verified pieces; re-check piece hashes after recovery.
- Keep a rolling speed estimate and expose peer count, tracker health, and retry state.
- Never promise a constant speed: seed availability, routing, ISP, Wi-Fi/Ethernet, and PS4 storage determine the ceiling.

## Malware scanning contract

A real scanner must be integrated as a separate local component. A filename/extension check or a short list of byte patterns is **not** antivirus.

Required behavior:
- Scan completed files before presenting them as verified downloads.
- Use a maintained malware signature database and a documented update path.
- Treat scanner errors, unavailable signatures, and timeouts as **unknown**, not clean.
- On detection, stop the affected torrent and isolate its output directory.
- Present detection name, file path, signature timestamp, and scan status.
- Offer explicit user choices: keep/continue only after a clear warning, or delete the affected torrent's owned files.
- Deletion must use a manifest created by the client, canonicalize every path, reject symlinks/path traversal, and never recurse outside that torrent's dedicated directory.
- Never scan or delete unrelated files or PS4 system directories.
- Do not execute downloaded files or auto-install PKGs.

ClamAV is a candidate only after its engine and signature format are proven buildable and maintainable on the PS4 target. If that cannot be achieved, use a clearly named supported scanner or report that scanning is unavailable; do not label a hash reputation check as antivirus.

## Validation gates

Each feature requires:
- host unit tests and malformed-packet/metainfo tests;
- bounded memory and socket lifetime tests;
- PS4 14.02 + GoldHEN hardware tests;
- a legal, well-seeded test torrent for throughput and recovery measurements;
- explicit failure behavior when DNS, trackers, DHT bootstrap, storage, or signature updates are unavailable.

A successful CI build is not proof of runtime compatibility. No feature is marked complete until its tests pass.
