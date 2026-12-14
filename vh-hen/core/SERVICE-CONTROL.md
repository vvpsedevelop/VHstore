# Service Control API

The service-control façade exposes four bounded operations against services already registered with ServiceManager: inspect, start, stop, and restart.

## Contract

- No heap allocation, threads, sockets, syscalls, filesystem access, or console ABI.
- A service is addressed by its exact registered name.
- The response contains the operation result and post-operation ServiceInfo when the service remains registered.
- Restart stops a running service and starts it again. Registered or stopped services are started directly.
- A service in Failed state is fail-closed: restart returns StartFailed and does not call its start callback. Resetting failed services is outside this API.
- Unknown service names return NotFound; unknown operation values and empty names return InvalidArgument.
- The caller must serialize access to ServiceManager, its event log, and callback-owned state.

## Integration

Link src/service_control.cpp with the safety core and include vh/service_control.hpp. Call execute_service_operation(manager, ServiceOperation::Inspect, "network") to inspect, or use Start, Stop, and Restart for lifecycle operations.

This is a host-testable userland interface. It is not a GoldHEN control endpoint, PS4 syscall bridge, kernel interface, or firmware 14.02 activator.

## Tests

vh_service_control_tests covers inspection, start, stop, restart, failed-start behavior, unknown services, invalid operations, and empty names.
