# Runtime status snapshot

The userland diagnostics layer captures a fixed-size point-in-time snapshot of
runtime state, each registered service's bounded name and state, aggregate
running/failed/inactive counts, event-ring size, and latest event metadata.

capture_runtime_status() only reads the service manager and event log. It
does not invoke service callbacks, perform I/O, allocate memory, or access
console-specific interfaces. The caller must serialize access to both sources
while capturing; the snapshot is a point-in-time copy, not a synchronization
primitive. The snapshot holds at most kMaxServices entries.

This is host-side diagnostic infrastructure only. It does not imply PS4
firmware compatibility or provide a launchable HEN payload.
