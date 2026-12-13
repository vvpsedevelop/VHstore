#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vh/system_diagnostics.hpp"
#include <cassert>
#include <cstring>
namespace {
struct Fixture { vh::NetworkStatus status{}; bool ok{true}; };
bool read_network(void* context, vh::NetworkStatus& out) noexcept {
    auto& fixture = *static_cast<Fixture*>(context);
    if (!fixture.ok) return false;
    out = fixture.status;
    return true;
}
}
int main() {
    vh::ServiceManager manager;
    vh::EventLog log;
    vh::SystemDiagnosticsSnapshot snapshot{};
    Fixture fixture{};
    fixture.status.state = vh::NetworkLinkState::Connected;
    std::strcpy(fixture.status.ipv4, "192.168.0.9");
    vh::NetworkDiagnosticsProvider provider{read_network, &fixture};
    assert(vh::capture_system_diagnostics(vh::RuntimeState::Prepared, manager, log, &provider, snapshot));
    assert(snapshot.runtime.runtime_state == vh::RuntimeState::Prepared);
    assert(snapshot.network.state == vh::NetworkLinkState::Connected);
    char output[768]{};
    std::size_t written = 0;
    assert(vh::format_system_diagnostics(snapshot, output, sizeof(output), written));
    assert(written == std::strlen(output));
    assert(std::strstr(output, "runtime_state=prepared\n") != nullptr);
    assert(std::strstr(output, "network_state=connected\n") != nullptr);
    assert(std::strstr(output, "network_ipv4=192.168.0.9\n") != nullptr);
    assert(vh::capture_system_diagnostics(vh::RuntimeState::Dormant, manager, log, nullptr, snapshot));
    assert(snapshot.network.state == vh::NetworkLinkState::Unavailable);
    fixture.ok = false;
    assert(!vh::capture_system_diagnostics(vh::RuntimeState::Active, manager, log, &provider, snapshot));
    char tiny[16] = "occupied";
    written = 42;
    assert(!vh::format_system_diagnostics(snapshot, tiny, sizeof(tiny), written));
    assert(written == 0 && tiny[0] == '\0');
    snapshot.network.state = vh::NetworkLinkState::Connected;
    std::memset(snapshot.network.ipv4, '9', sizeof(snapshot.network.ipv4));
    written = 7;
    assert(!vh::format_system_diagnostics(snapshot, output, sizeof(output), written));
    assert(written == 0 && output[0] == '\0');
    return 0;
}
