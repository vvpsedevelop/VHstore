#pragma once
#include "vh/network_status.hpp"
#include "vh/runtime.hpp"
#include "vh/runtime_status.hpp"
#include <cstddef>
namespace vh {
struct SystemDiagnosticsSnapshot { RuntimeStatusSnapshot runtime{}; NetworkStatus network{}; };
bool capture_system_diagnostics(RuntimeState runtime_state, const ServiceManager& manager, const EventLog& event_log, const NetworkDiagnosticsProvider* network_provider, SystemDiagnosticsSnapshot& out) noexcept;
bool format_system_diagnostics(const SystemDiagnosticsSnapshot& snapshot, char* destination, std::size_t capacity, std::size_t& written) noexcept;
} // namespace vh
