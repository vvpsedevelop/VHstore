# VHstore LAN companion protocol (v1)

## Goal
VHstore Desktop is a PC catalogue and remote-queue client. It does not download
or relay game files. It submits a catalog ID to the PS4; the PS4 resolves that
ID against its own validated catalog and performs the transfer itself. This
allows the PC to be shut down after the console has acknowledged the job.

## Network
- Discovery: UDP broadcast to 255.255.255.255:38741.
- Request bytes: VHSTORE_DISCOVER_V1.
- Response: ASCII prefix "VHSTORE_CONSOLE_V1 " followed by UTF-8 JSON, e.g.
  {"protocol":1,"ip":"192.168.1.50","port":38742,"name":"VHstore PS4"}.
- Control API: HTTP on the console LAN address, TCP port 38742.
- Bind only to the console LAN interface; never expose the service to WAN.
- Pairing is required. A short-lived one-time code is displayed in the PS4 app.
  Pairing returns a random bearer token. Store only a token hash on console.
- Reject requests from outside the local subnet and rate-limit pairing attempts.

## Endpoints
POST /api/v1/pair
Request: {"code":"123456","client":"VHstore Desktop"}
Response: {"protocol":1,"token":"<random-token>"}
The code expires after 2 minutes and is single-use. Use constant-time
comparison. The token must have at least 128 bits of entropy.

GET /api/v1/status
Requires Authorization: Bearer <token>. Returns protocol version, console
identity, GoldHEN status, free storage and worker status. Never return secrets.

POST /api/v1/queue
Request: {"protocol":1,"request_id":"<uuid>","catalog_id":"supertuxkart-ps4","pair_token":"<token>"}
Response: {"accepted":true,"job_id":"<id>","message":"Added to PS4 queue"}

The receiver must authenticate the token and local-subnet origin; validate
protocol, request ID and catalog ID; resolve the ID from the console's own
catalog; re-check license/permission and download mode; persist the job before
returning accepted=true; deduplicate request IDs; and return explicit failure
if the background worker is unavailable.

Never accept a URL, filesystem path, torrent, magnet, package URL, arbitrary
command, or destination from the PC. A release-page URL is not a downloadable
artifact. Reject catalog entries without a developer-authorized direct artifact
or verified release resolver.

## Security
Pairing is local and explicit. UDP discovery is not proof of identity. Do not
permit unauthenticated arbitrary HTTP URLs, file paths, shell commands or PKG
installation requests. Cap JSON bodies at 16 KiB. Use an allowlist of catalog
IDs, not user-supplied download URLs. Guest Wi-Fi/client isolation may prevent
discovery and control traffic.

## Implementation status
The desktop GUI and its discovery/pair/queue client are included. The PS4-side
UDP responder, HTTP API, pairing UI, queue receiver and worker are not yet
implemented. Until then the client cannot connect to a production console and
must report connection failure rather than pretend a job started.
