# VH Torrent Resident Service

Status: implementation scaffold only. This is not a downloadable service and must not be installed on a console.

## Goal

Move the BitTorrent worker out of the foreground VHstore app into an explicitly loaded GoldHEN PRX. VHstore remains the UI/controller. The PRX owns the queue, peer sockets, piece verification, resume state, and progress notifications.

## Process model

- GoldHEN loads `vh_torrent_service.prx` only after the user explicitly enables it.
- The PRX starts one bounded worker and exposes a loopback-only control endpoint.
- VHstore submits a validated .torrent path and receives a job ID.
- The service persists only its own queue/state under its dedicated data directory.
- On app exit, the PRX continues only while GoldHEN keeps the plugin loaded.
- On unload or shutdown, the worker stops accepting jobs, flushes verified resume state, closes sockets, and exits.
- Native notifications report state; they do not perform work.

## Required implementation gates

1. Build the PRX against a pinned GoldHEN Plugin SDK commit.
2. Implement and host-test the IPC protocol, bounded request parser, queue state machine, and resume manifest.
3. Port the existing torrent engine into the PRX worker without duplicating UI code.
4. Verify that the plugin remains loaded after VHstore closes on the exact GoldHEN build and PS4 firmware.
5. Test queue recovery, unload, app relaunch, network loss, storage-full, and malformed requests on hardware.
6. Test Rest Mode separately. Do not advertise Rest Mode downloads unless repeated hardware tests prove that the plugin remains scheduled and networking/storage remain available.

## Safety constraints

- No kernel patches, firmware writes, boot persistence, or automatic plugin loading.
- Loopback control only; no LAN-facing control socket.
- Bounded queue and request sizes; validate all paths against the service-owned directory.
- Never auto-install downloaded PKG files.
- No claim of background operation or Rest Mode support until hardware validation passes.

## Upstream basis

The PRX entry-point and build layout are based on the GoldHEN Plugins Repository template. SDK and toolchain versions must be pinned in CI before producing a test artifact.