# VH userland service supervisor

The native VH core now includes a fixed-capacity service supervisor intended for ordinary userland components only.

## Contract

- Maximum of eight registered services.
- Fixed-size service names; no heap allocation in the supervisor.
- Explicit start, stop, and health callbacks.
- Startup failure triggers cleanup for the failing service and reverse-order rollback of already-started services.
- A failed health check stops the failing service and all other running services, then records the failure.
- Shutdown is reverse-order and idempotent for services that are not running.
- No syscalls, kernel access, PRX loading, process-memory access, or console-specific ABI is implemented.

## Build and test

The vh_service_manager_tests CTest target covers registration validation, duplicate names, capacity limits, successful lifecycle, startup rollback, health failure, and service state reporting.

Passing the host test demonstrates only the generic C++ lifecycle contract. It does not establish PS4 compatibility or make VH HEN launchable.

## Bounded diagnostic event log

The core also exposes `vh/event_log.hpp`, a fixed-capacity 64-record ring for
runtime and service diagnostics. Records carry caller-assigned sequence numbers,
severity, event code, and a bounded printable message. Oldest records are
overwritten when capacity is reached. The log is in-memory only and deliberately
does not invent timestamps, persist data, or assume thread safety; its owner
must serialize access. The `vh_event_log_tests` CTest target verifies ordering,
overflow behavior, truncation, and clearing.
