#include "vh/runtime_diagnostics.hpp"
namespace vh {
namespace {
class Writer final {
public:
    Writer(char* destination, std::size_t capacity) noexcept
        : destination_(destination), capacity_(capacity) {}
    bool append(char value) noexcept {
        if (used_ + 1 >= capacity_) return false;
        destination_[used_++] = value;
        destination_[used_] = '\0';
        return true;
    }
    bool text(const char* value) noexcept {
        while (*value != '\0') {
            if (!append(*value++)) return false;
        }
        return true;
    }
    bool number(std::uint64_t value) noexcept {
        char digits[20]{};
        std::size_t count = 0;
        do {
            digits[count++] = static_cast<char>('0' + (value % 10));
            value /= 10;
        } while (value != 0 && count < sizeof(digits));
        while (count != 0) if (!append(digits[--count])) return false;
        return true;
    }
    std::size_t size() const noexcept { return used_; }
private:
    char* destination_;
    std::size_t capacity_;
    std::size_t used_{0};
};
const char* state_name(RuntimeState state) noexcept {
    switch (state) {
    case RuntimeState::Dormant: return "dormant";
    case RuntimeState::Prepared: return "prepared";
    case RuntimeState::Active: return "active";
    case RuntimeState::Stopping: return "stopping";
    case RuntimeState::Stopped: return "stopped";
    case RuntimeState::Failed: return "failed";
    }
    return "unknown";
}
const char* service_state_name(ServiceState state) noexcept {
    switch (state) {
    case ServiceState::Empty: return "empty";
    case ServiceState::Registered: return "registered";
    case ServiceState::Running: return "running";
    case ServiceState::Stopped: return "stopped";
    case ServiceState::Failed: return "failed";
    }
    return nullptr;
}
bool valid_service_name(const char* name) noexcept {
    bool terminated = false;
    for (std::size_t i = 0; i < kServiceNameCapacity; ++i) {
        const char ch = name[i];
        if (ch == '\0') { terminated = true; break; }
        const bool valid = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                           (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        if (!valid) return false;
    }
    return terminated;
}
const char* level_name(EventLevel level) noexcept {
    switch (level) {
    case EventLevel::Info: return "info";
    case EventLevel::Warning: return "warning";
    case EventLevel::Error: return "error";
    }
    return "unknown";
}
bool field(Writer& out, const char* key, const char* value) noexcept {
    return out.text(key) && out.text(value) && out.append('\n');
}
bool numeric_field(Writer& out, const char* key, std::uint64_t value) noexcept {
    return out.text(key) && out.number(value) && out.append('\n');
}
} // namespace
bool format_runtime_diagnostics(const RuntimeStatusSnapshot& snapshot,
                                char* destination,
                                std::size_t capacity,
                                std::size_t& written) noexcept {
    written = 0;
    if (destination == nullptr || capacity == 0) return false;
    destination[0] = '\0';
    if (snapshot.service_count > kMaxServices) return false;
    for (std::size_t i = 0; i < snapshot.service_count; ++i) {
        if (!valid_service_name(snapshot.services[i].name) ||
            service_state_name(snapshot.services[i].state) == nullptr) return false;
    }
    Writer out(destination, capacity);
    bool ok = field(out, "format_version=", "2") &&
        field(out, "runtime_state=", state_name(snapshot.runtime_state)) &&
        numeric_field(out, "services_total=", snapshot.service_count) &&
        numeric_field(out, "services_running=", snapshot.running_services) &&
        numeric_field(out, "services_failed=", snapshot.failed_services) &&
        numeric_field(out, "services_inactive=", snapshot.inactive_services) &&
        numeric_field(out, "events_total=", snapshot.event_count);
    for (std::size_t i = 0; ok && i < snapshot.service_count; ++i) {
        ok = out.text("service.") && out.number(i) && field(out, ".name=", snapshot.services[i].name) &&
             out.text("service.") && out.number(i) && field(out, ".state=", service_state_name(snapshot.services[i].state));
    }
    if (ok && snapshot.has_latest_event) {
        ok = numeric_field(out, "latest_event_sequence=", snapshot.latest_event_sequence) &&
             field(out, "latest_event_level=", level_name(snapshot.latest_event_level)) &&
             numeric_field(out, "latest_event_code=", static_cast<std::uint16_t>(snapshot.latest_event_code));
    } else if (ok) {
        ok = field(out, "latest_event=", "none");
    }
    if (!ok) {
        destination[0] = '\0';
        return false;
    }
    written = out.size();
    return true;
}
} // namespace vh
