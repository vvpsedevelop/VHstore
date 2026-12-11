# PS4 Torrent client — implementation plan

Target: PS4 firmware 14.02 with GoldHEN, non-persistent userland application.

## Release boundary

This directory currently contains a UI prototype only. It does not contain a BitTorrent engine, FTP daemon, PS4 executable, or installable PKG. The preview reports the engine as disconnected and does not pretend selected files are downloading.

## Product behavior

- Native PS4 PKG, launched manually by the user; no startup persistence and no system firmware writes.
- Receive .torrent files through a local-network FTP endpoint into /data/torrents/.
- Also support USB import and magnet links once the engine is integrated.
- Download data into /data/torrent-downloads/; never trust paths supplied by torrent metadata.
- Queue: add, pause, resume, remove, verify, progress, ETA, peers, seeds, download/upload rates, and error state.
- No app logo or store branding inside the client UI.

## Performance policy

The default profile is Maximum practical throughput, not an unsafe fixed peer count:
1. Measure actual network and disk write rate; adapt peer and request concurrency to sustained throughput.
2. Use bounded piece and disk caches; flush safely and avoid unbounded memory growth.
3. Prefer wired Ethernet when available; do not claim speed improvements the network cannot provide.
4. Keep download limit unlimited by default; apply a conservative upload ceiling to preserve download capacity and LAN responsiveness.
5. Back off on repeated tracker/peer errors and avoid retry storms.
6. Expose advanced limits only after stable defaults are validated on real hardware.

No client can exceed available seed bandwidth, tracker/peer availability, network, or disk performance.

## Security requirements

- Parse bencode with strict input, nesting, integer, string-length, and allocation bounds.
- Reject absolute paths, dot-dot traversal, empty path components, and unsafe separators.
- Resolve every output path under the fixed download root before creating or writing files.
- Never execute downloaded content. A torrent is data, not an installer.
- Do not auto-install PKG files. Downloaded PKGs remain ordinary files for explicit user review and installation.
- Bind FTP to the local interface, require credentials, and show the listening address and port in the UI.
- Stop the service and close sockets cleanly when the app exits.

## Native implementation phases

1. PS4 app shell and DualShock 4 navigation.
2. Bounded bencode/metainfo parser with adversarial test corpus.
3. FTP receiver with path allow-list and atomic file handoff.
4. BitTorrent engine integration and license review; verify PS4 ABI, TLS, DNS, sockets, and storage behavior.
5. Queue manager, adaptive disk/network tuning, and UI-to-engine event bridge.
6. OpenOrbis build, PKG metadata, reproducible CI artifact, SHA-256 manifest.
7. Hardware validation on 14.02 + GoldHEN: cold launch, FTP transfer, torrent parsing, pause/resume, long transfer, low-space behavior, shutdown, and recovery.

## Performance acceptance tests

- Sustained transfer with several well-seeded legal test torrents on Ethernet and Wi-Fi.
- Compare throughput against the same console's measured network and disk ceilings.
- No memory growth over a long transfer; bounded cache and peer counts.
- Correct recovery after tracker timeout, peer disconnect, app suspend, and low disk space.
- No writes outside the download root when tested with malicious metainfo paths.

A successful desktop build is not proof of PS4 compatibility. No PKG is to be advertised as working until physical-console validation is recorded.
