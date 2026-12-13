# Runtime diagnostics document

format_runtime_diagnostics() serializes a previously captured
RuntimeStatusSnapshot into caller-owned storage as a stable UTF-8/ASCII
key=value document. Format version 2 includes runtime state, aggregate service
counts, each registered service's index/name/state, event count, and either
latest event metadata or latest_event=none.

Service names and states are validated before serialization so malformed
snapshots cannot inject arbitrary lines into the report. The formatter performs
no allocation, I/O, callbacks, locking, or console-specific operations. The
caller must capture the snapshot under the synchronization policy documented
in RUNTIME-STATUS.md and provide a buffer large enough for the complete
document plus the terminating NUL. On insufficient capacity, the function
returns false, resets written to zero, and empties the destination's first
byte. This is a host-side diagnostics interface, not a network endpoint, PS4
syscall adapter, or proof of firmware compatibility.
