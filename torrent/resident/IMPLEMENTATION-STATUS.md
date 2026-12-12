# VHstore resident downloader — implementation status

## Implemented in this branch

- GoldHEN PRX links the BitTorrent session engine and starts a resident worker when the plugin loads.
- The worker is independent of the VHstore screen process. Closing the UI does not itself stop the worker; unloading the GoldHEN plugin does.
- The worker scans .torrent files in /data/pkg/torrents, /data/torrents, /mnt/usb0, /mnt/usb0/torrents, /mnt/usb1, and /mnt/usb1/torrents.
- Queue paths are persisted in /data/pkg/vhstore/queue.txt (maximum 128 jobs). Completed paths are recorded in /data/pkg/vhstore/completed.txt; live state is written to /data/pkg/vhstore/status.json.
- On restart, PieceManager re-reads existing data pieces and accepts them only when their SHA-1 matches the torrent metadata. File sizing uses ftruncate so reopening a download does not overwrite the last byte of an existing file.
- The local API listens only on 127.0.0.1:18442. GET /v1/health and GET /v1/status expose service state. POST /v1/torrent?name=<safe-name>.torrent accepts a raw .torrent file body (maximum 2 MiB) and saves it atomically under /data/pkg/torrents/.
- The web UI uploads .torrent files to the local service and polls live progress.
- Native PS4 toast notifications are sent when a download starts, at 25%, 50%, 75%, and on completion/error.

## Verification performed

- Cross-compilation of the resident PRX with the pinned GoldHEN SDK and OpenOrbis toolchain.
- Host integration tests for SHA-1, bencode, metainfo, peer/piece handling, and a local tracker/peer download.
- Host resume test: after completing a torrent, a fresh PieceManager reopens the output and re-hashes the existing pieces as complete.

## Not certified yet

- No physical PS4 14.02 test has been run. PRX compilation is not proof of runtime compatibility.
- Closing the VHstore UI while the GoldHEN plugin remains loaded is the intended operating model, but must be verified on the console.
- Rest Mode suspends normal homebrew execution on many PS4 configurations. This PRX cannot guarantee network downloads while the console is in Rest Mode. Only a real-console suspend/resume test can establish behavior; do not treat Rest Mode support as implemented.
- PS4 notifications here are native toast messages at milestones, not a persistent download item in the system notification center.
- Current engine protocol limits remain: HTTP trackers and compact peers; no magnet links, UDP trackers, DHT, PEX, or uTP.
- The service downloads data only. It does not install PKG files automatically.

## API contract

- GET http://127.0.0.1:18442/v1/health
- GET http://127.0.0.1:18442/v1/status
- POST http://127.0.0.1:18442/v1/torrent?name=sample.torrent
  - Request body: raw .torrent bytes
  - Content-Type: text/plain is accepted for browser simple-CORS upload
  - Maximum body: 2 MiB
  - Filename is restricted to ASCII letters, digits, dot, underscore, and hyphen
