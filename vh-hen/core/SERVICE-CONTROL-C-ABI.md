# C ABI for Service Control

The header vh/service_control_c.h exposes the bounded service-control façade to C translation units.

## Lifetime and threading

- Pass a pointer to a live vh::ServiceManager as the opaque manager argument.
- The manager remains owned by its C++ creator. The C ABI never allocates, destroys, or retains it.
- The caller serializes access to the manager, event log, and callback-owned data.
- service_name must be a NUL-terminated ASCII identifier of 1–23 characters.
- The response is written after basic argument and operation validation.
- Result and state enum numeric values are fixed in the public header and match the core enum ordering.

## Build

The vh_service_control_c_tests target compiles its caller as C and links the implementation as C++. It verifies inspect/start/stop, not-found, invalid-operation, null-pointer, and empty-name paths.

This is a host-side integration boundary. It does not itself provide a PS4 process entry point, exploit, kernel privilege transition, syscall implementation, or package installer.
