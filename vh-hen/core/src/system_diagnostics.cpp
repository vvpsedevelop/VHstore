#include "vh/system_diagnostics.hpp"
#include "vh/runtime_diagnostics.hpp"
namespace vh {
namespace {
const char* network_state_name(NetworkLinkState state) noexcept {
    switch (state) {
    case NetworkLinkState::Unavailable: return "unavailable";
    case NetworkLinkState::Disconnected: return "disconnected";
    case NetworkLinkState::Connecting: return "connecting";
    case NetworkLinkState::Connected: return "connected";
    case NetworkLinkState::Error: return "error";
    }
    return "unknown";
}
bool valid_optional_address(const char* address) noexcept {
    return address[0] == '\0' || is_valid_ipv4_text(address, kIpv4TextCapacity);
}
bool valid_network_snapshot(const NetworkStatus& network) noexcept {
    switch (network.state) {
    case NetworkLinkState::Unavailable:
    case NetworkLinkState::Disconnected:
    case NetworkLinkState::Connecting:
    case NetworkLinkState::Error:
        return network.ipv4[0] == '\0' && network.gateway[0] == '\0' &&
               network.dns_primary[0] == '\0' && network.dns_secondary[0] == '\0';
    case NetworkLinkState::Connected:
        return is_valid_ipv4_text(network.ipv4, sizeof(network.ipv4)) &&
               valid_optional_address(network.gateway) &&
               valid_optional_address(network.dns_primary) &&
               valid_optional_address(network.dns_secondary);
    }
    return false;
}
bool append_text(char* out, std::size_t cap, std::size_t& used, const char* text) noexcept {
    while (*text != '\0') {
        if (used + 1 >= cap) return false;
        out[used++] = *text++;
        out[used] = '\0';
    }
    return true;
}
bool append_field(char* out, std::size_t cap, std::size_t& used,
                  const char* key, const char* value) noexcept {
    return append_text(out, cap, used, key) &&
           append_text(out, cap, used, value) &&
           append_text(out, cap, used, "\n");
}
}
bool capture_system_diagnostics(RuntimeState runtime_state,
                                const ServiceManager& manager,
                                const EventLog& event_log,
                                const NetworkDiagnosticsProvider* provider,
                                SystemDiagnosticsSnapshot& out) noexcept {
    SystemDiagnosticsSnapshot candidate{};
    if (!capture_runtime_status(runtime_state, manager, event_log, candidate.runtime)) return false;
    if (provider != nullptr && !capture_network_status(*provider, candidate.network)) return false;
    out = candidate;
    return true;
}
bool format_system_diagnostics(const SystemDiagnosticsSnapshot& snapshot,
                               char* destination, std::size_t capacity,
                               std::size_t& written) noexcept {
    written = 0;
    if (destination == nullptr || capacity == 0) return false;
    destination[0] = '\0';
    if (!valid_network_snapshot(snapshot.network)) return false;
    char runtime[512]{};
    std::size_t runtime_size = 0;
    if (!format_runtime_diagnostics(snapshot.runtime, runtime, sizeof(runtime), runtime_size)) return false;
    std::size_t used = 0;
    const bool ok = append_text(destination, capacity, used, runtime) &&
        append_field(destination, capacity, used, "network_state=", network_state_name(snapshot.network.state)) &&
        append_field(destination, capacity, used, "network_ipv4=", snapshot.network.ipv4) &&
        append_field(destination, capacity, used, "network_gateway=", snapshot.network.gateway) &&
        append_field(destination, capacity, used, "network_dns_primary=", snapshot.network.dns_primary) &&
        append_field(destination, capacity, used, "network_dns_secondary=", snapshot.network.dns_secondary);
    if (!ok) {
        destination[0] = '\0';
        return false;
    }
    written = used;
    return true;
}
} // namespace vh
