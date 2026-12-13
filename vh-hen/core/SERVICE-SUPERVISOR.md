# VH userland service supervisor

The native VH core includes a fixed-capacity service supervisor intended for ordinary userland components only.

## Contract

- Maximum of eight registered services.
- Fixed-size service names; no heap allocation in the supervisor.
- Explicit start, stop, and health callbacks.
- Startup failure triggers cleanup for the failing service and reverse-order rollback of already-started services.
- A failed health check stops the failing service and all other running services.
- Shutdown is reverse-order and idempotent for services that are not running.
- No syscalls, kernel access, PRX loading, process-memory access, or console-specific ABI is implemented.

## Bounded diagnostics integration

ServiceManager::set_event_log() optionally attaches a caller-owned EventLog.
When attached, the manager records service start, stop, startup failure, and
health-check failure events. Sequence numbers start at one for each manager
instance. The event log must outlive the attachment; detach it with
set_event_log(nullptr) before destroying the log.

The event log has a fixed capacity of 64 records and bounded printable messages.
When full, it overwrites the oldest record. It is in-memory only and is not
thread-safe; the runtime owner must serialize service-manager and log access.
Without an attached log, service lifecycle behavior is unchanged.

## Build and test

The vh_service_manager_tests CTest target covers registration, lifecycle,
rollback, health failure, and event emission. The vh_event_log_tests target
covers ring ordering, overflow, truncation, and clearing.

Passing host tests demonstrates only generic C++ lifecycle and diagnostic
contracts. It does not establish PS4 compatibility or make VH HEN launchable.
