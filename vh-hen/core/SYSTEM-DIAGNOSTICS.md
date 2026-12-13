# Unified system diagnostics

`SystemDiagnosticsSnapshot` combines the runtime/service/event snapshot with a validated network snapshot.

`capture_system_diagnostics()` builds a temporary value and publishes it only after all requested providers succeed. Passing a null network provider explicitly records the network state as unavailable. The caller must serialize access to the service manager, event log, and provider context while capture is in progress.

`format_system_diagnostics()` emits the runtime key=value document followed by network state, IPv4, gateway, and DNS fields. Output is bounded and all-or-nothing: insufficient capacity or malformed network snapshot data clears the destination and returns false. Address fields are validated again during formatting so manually constructed snapshots cannot inject arbitrary text or unterminated strings.

This is a host-side aggregation API. It does not implement a PS4 network adapter, network endpoint, syscall bridge, exploit, or firmware compatibility layer.
