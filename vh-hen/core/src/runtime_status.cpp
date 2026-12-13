#include "vh/runtime_status.hpp"
namespace vh {
bool capture_runtime_status(RuntimeState runtime_state,
                            const ServiceManager& manager,
                            const EventLog& event_log,
                            RuntimeStatusSnapshot& out) noexcept {
    RuntimeStatusSnapshot snapshot{};
    snapshot.runtime_state = runtime_state;
    snapshot.service_count = manager.count();
    if (snapshot.service_count > kMaxServices) return false;
    for (std::size_t i = 0; i < snapshot.service_count; ++i) {
        ServiceInfo info{};
        if (!manager.get_info(i, info)) return false;
        snapshot.services[i] = info;
        switch (info.state) {
        case ServiceState::Running: ++snapshot.running_services; break;
        case ServiceState::Failed: ++snapshot.failed_services; break;
        case ServiceState::Empty:
        case ServiceState::Registered:
        case ServiceState::Stopped: ++snapshot.inactive_services; break;
        default: return false;
        }
    }
    snapshot.event_count = event_log.size();
    if (snapshot.event_count != 0) {
        EventRecord latest{};
        if (!event_log.read_oldest(snapshot.event_count - 1, latest)) return false;
        snapshot.has_latest_event = true;
        snapshot.latest_event_sequence = latest.sequence;
        snapshot.latest_event_level = latest.level;
        snapshot.latest_event_code = latest.code;
    }
    out = snapshot;
    return true;
}
} // namespace vh
