# VH Torrent Resident Service

Current status: resident BitTorrent worker is linked into the GoldHEN PRX and builds in CI. Host integration and restart-resume tests pass. Physical PS4 14.02 runtime and Rest Mode are not certified.

## Process model

- GoldHEN loads the resident PRX independently of the VHstore foreground screen.
- The PRX owns the torrent session, peer sockets, queue scan, status endpoint, and native toast notifications.
- VHstore uploads a .torrent file to the loopback-only service at 127.0.0.1:18442.
- Closing the VHstore screen should not stop the worker while GoldHEN keeps the plugin loaded.
- Unloading the plugin stops the worker; normal Rest Mode may suspend it.

## Implemented

- BitTorrent session engine compiled into the PRX.
- Persistent queue paths and completed-job ledger under /data/pkg/vhstore/.
- SHA-1 revalidation of existing pieces at startup to resume only verified data.
- Atomic .torrent upload endpoint, maximum 2 MiB, loopback only.
- Live status endpoint and web UI polling.
- Native toast notifications at start, 25%, 50%, 75%, completion, and error.
- Host integration and resume tests are part of CI.

See IMPLEMENTATION-STATUS.md for the exact API and limitations.

## Required console validation

1. Load the plugin through the user's existing GoldHEN plugin management flow.
2. Verify GET /v1/health and GET /v1/status from the PS4.
3. Add a legal test torrent, start downloading, close VHstore, and confirm that progress continues.
4. Reopen VHstore and confirm that queue/progress is restored.
5. Repeat with network loss and reconnect, then a controlled plugin unload/reload.
6. Test Rest Mode separately for at least 10 suspend/resume cycles. Do not advertise Rest Mode downloads unless every cycle passes without data loss, freeze, or system error.

## Safety constraints

- No kernel patches, firmware writes, boot persistence, or automatic plugin loading.
- The control socket binds only to 127.0.0.1; it is not exposed to the LAN.
- No automatic PKG installation.
- Never install an untested PRX on a console that is already showing stability errors.
- A successful CI build does not prove runtime compatibility or Rest Mode operation.

## Engine limitations

Current engine support is HTTP trackers and compact peer lists. Magnet links, UDP trackers, DHT, PEX, and uTP are not implemented. Native toast messages are not a persistent item in the PS4 notification center.
