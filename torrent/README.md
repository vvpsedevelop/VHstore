# PS4 Torrent client — implementation plan

Target: PS4 firmware 14.02 with GoldHEN, non-persistent userland application.

## Release boundary

This project has two separate PS4 components with different roles:

- **Native VHstore Torrent PKG:** a foreground PS4 homebrew application built from the pinned upstream PS4 torrent client plus VHstore patches. It can download while the app is running. Closing the app stops its foreground process; this package alone does not provide background downloading.
- **Resident GoldHEN PRX:** an experimental optional service intended to keep the torrent worker alive after the UI closes. It is not part of the native PKG yet, is not certified on PS4 14.02, and must not be installed until loader ABI and hardware tests pass.

The native PKG is the primary installable application. It is built through the OpenOrbis pipeline and uploaded as a GitHub Actions artifact. A successful CI build does not certify runtime compatibility; the package must still be tested on a physical PS4 14.02 + GoldHEN.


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

## VHstore build pipeline (work in progress)

VHstore builds the upstream PS4 Torrent implementation from the pinned source revision
`d43393ac009724f90e7d8786dc293c10fd0c8dae`, applies a local path-component validation
patch, runs the upstream host integration tests, and then attempts an OpenOrbis FPKG build.
The workflow artifact is not considered a release until the workflow succeeds and the
resulting package is inspected and tested on a physical PS4 14.02 + GoldHEN.

The native startup screen now remains open when no torrent is present. Once a `.torrent` is placed in the library folders, the first discovered item is shown; Cross (X) starts it and Circle refreshes the scan. This is an initial single-item selection flow, not yet a full multi-file browser or in-app file transfer.

The current upstream application is intentionally limited:
- It scans for the first `.torrent` file in its supported folders.
- It does not currently implement magnet links, DHT, PEX, UDP/HTTPS trackers, or seeding.
- The application does not run its own FTP daemon. Use GoldHEN's existing FTP service
  (typically port 2121) to copy a legal `.torrent` file to `/data/pkg/torrents/`,
  then launch the application. The directory is created by the app if writable.
- Downloads are data files only. They are not auto-installed.

The CI build is a reproducible build attempt, not a claim of tested firmware compatibility.
A successful PKG build still requires on-console validation before it is called working.


## Planned engine upgrade

The direct-transfer engine upgrade contract is tracked in [ENGINE_UPGRADE.md](ENGINE_UPGRADE.md). It covers tracker tiers, UDP trackers (BEP 15), DHT (BEP 5), PEX (BEP 11), adaptive peer scheduling, verified resume, and a real local malware scanner with per-download isolation. These are requirements, not claims that the current upstream client already supports them. Each feature must pass host tests and PS4 14.02 hardware validation before release.


## PKG payload downloads

A `.pkg` file can be downloaded when it is included as a payload in a supported `.torrent` (single-file or multi-file). The client writes it as an ordinary file under the selected download directory, verifies torrent pieces against the torrent's SHA-1 hashes, and displays a PKG-specific completion notice. It does not install or execute the package. A standalone `.pkg` file is not itself a torrent; direct HTTP downloads and magnet/DHT discovery are separate features and are not claimed here.
