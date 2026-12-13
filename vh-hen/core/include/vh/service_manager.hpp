#pragma once
#include "vh/event_log.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace vh {
constexpr std::size_t kMaxServices = 8;
constexpr std::size_t kServiceNameCapacity = 24;
enum class ServiceState : std::uint8_t { Empty = 0, Registered = 1, Running = 2, Stopped = 3, Failed = 4 };
enum class ServiceResult : std::uint8_t { Ok = 0, InvalidArgument, DuplicateName, CapacityExceeded, StartFailed, NotFound };
struct ServiceCallbacks {
    bool (*start)(void* context) noexcept;
    void (*stop)(void* context) noexcept;
    bool (*healthy)(void* context) noexcept;
    void* context;
};
struct ServiceInfo { char name[kServiceNameCapacity]; ServiceState state; };
/* Fixed-capacity userland supervisor. No heap, syscalls, threads, or console ABI.
 * Callbacks are independently reviewed userland services. Optional event log
 * is caller-owned; serialize all access and keep it alive while attached. */
class ServiceManager final {
public:
    ServiceResult register_service(std::string_view name, const ServiceCallbacks& callbacks) noexcept;
    ServiceResult start_one(std::string_view name) noexcept;
    ServiceResult stop_one(std::string_view name) noexcept;
    ServiceResult start_all() noexcept;
    void stop_all() noexcept;
    ServiceResult poll_health() noexcept;
    void set_event_log(EventLog* log) noexcept;
    std::size_t count() const noexcept;
    bool get_info(std::size_t index, ServiceInfo& out) const noexcept;
private:
    struct Entry {
        std::array<char, kServiceNameCapacity> name{};
        ServiceCallbacks callbacks{};
        ServiceState state{ServiceState::Empty};
    };
    void record_event(EventLevel level, EventCode code, const Entry& entry) noexcept;
    std::array<Entry, kMaxServices> entries_{};
    std::size_t count_{0};
    EventLog* event_log_{nullptr};
    std::uint64_t next_event_sequence_{1};
};
} // namespace vh
