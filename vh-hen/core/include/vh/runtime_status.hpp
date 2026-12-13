#pragma once
#include "vh/event_log.hpp"
#include "vh/runtime.hpp"
#include "vh/service_manager.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace vh {
struct RuntimeStatusSnapshot {
    RuntimeState runtime_state{RuntimeState::Dormant};
    std::size_t service_count{0};
    std::array<ServiceInfo, kMaxServices> services{};
    std::size_t running_services{0};
    std::size_t failed_services{0};
    std::size_t inactive_services{0};
    std::size_t event_count{0};
    std::uint64_t latest_event_sequence{0};
    EventLevel latest_event_level{EventLevel::Info};
    EventCode latest_event_code{EventCode::RuntimePrepared};
    bool has_latest_event{false};
};
// Copies a consistent point-in-time view. Caller must serialize access to
// manager and log; this function performs no callbacks, allocation, or I/O.
bool capture_runtime_status(RuntimeState runtime_state,
                            const ServiceManager& manager,
                            const EventLog& event_log,
                            RuntimeStatusSnapshot& out) noexcept;
} // namespace vh
