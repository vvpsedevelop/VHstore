#pragma once
#include <cstddef>
#include <cstdint>
namespace vh {
constexpr std::size_t kIpv4TextCapacity = 16;
enum class NetworkLinkState : std::uint8_t { Unavailable = 0, Disconnected = 1, Connecting = 2, Connected = 3, Error = 4 };
struct NetworkStatus { NetworkLinkState state{NetworkLinkState::Unavailable}; char ipv4[kIpv4TextCapacity]{}; char gateway[kIpv4TextCapacity]{}; char dns_primary[kIpv4TextCapacity]{}; char dns_secondary[kIpv4TextCapacity]{}; };
struct NetworkDiagnosticsProvider { bool (*read_status)(void* context, NetworkStatus& out) noexcept{nullptr}; void* context{nullptr}; };
bool capture_network_status(const NetworkDiagnosticsProvider& provider, NetworkStatus& out) noexcept;
bool is_valid_ipv4_text(const char* address, std::size_t capacity) noexcept;
} // namespace vh
