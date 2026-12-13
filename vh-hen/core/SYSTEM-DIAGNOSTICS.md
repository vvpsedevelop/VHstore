# Unified system diagnostics

`SystemDiagnosticsSnapshot` combines the existing runtime/service/event snapshot with a validated network snapshot. `capture_system_diagnostics()` builds a temporary value and publishes it only after all requested providers succeed. Passing a null network provider explicitly records the network state as unavailable.

`format_system_diagnostics()` emits the runtime key=value document followed by network state, IPv4, gateway, and DNS fields. Output is bounded and all-or-nothing: insufficient capacity clears the destination and returns false. Capture synchronization remains the caller's responsibility for manager, event log, and provider context.

This is a host-side aggregation API. It does not implement a PS4 network adapter, network endpoint, syscall bridge, exploit, or firmware compatibility layer.
