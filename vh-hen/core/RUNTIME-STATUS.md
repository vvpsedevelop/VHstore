# Runtime status snapshot

The userland diagnostics layer can capture a fixed-size status snapshot containing
runtime state, registered service count, running/failed/inactive counts, event
ring size, and the most recent event metadata.

`capture_runtime_status()` only reads the service manager and event log. It
does not invoke service callbacks, perform I/O, allocate memory, or access
console-specific interfaces. The caller must serialize access to both sources
while capturing; the snapshot is a point-in-time copy, not a synchronization
primitive.

This is host-side diagnostic infrastructure only. It does not imply PS4
firmware compatibility or provide a launchable HEN payload.
