#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

constexpr std::size_t kEventLogCapacity = 64;
constexpr std::size_t kEventMessageCapacity = 80;

enum class EventLevel : std::uint8_t { Info = 0, Warning = 1, Error = 2 };
enum class EventCode : std::uint16_t {
    RuntimePrepared = 1,
    RuntimeActivated = 2,
    RuntimeStopping = 3,
    RuntimeStopped = 4,
    RuntimeFailed = 5,
    ServiceStarted = 16,
    ServiceStopped = 17,
    ServiceFailed = 18,
    HealthCheckFailed = 19,
    FeatureGateDenied = 32
};

struct EventRecord {
    std::uint64_t sequence{0};
    EventLevel level{EventLevel::Info};
    EventCode code{EventCode::RuntimePrepared};
    char message[kEventMessageCapacity]{};
};

/*
 * Bounded in-memory diagnostic ring. Caller supplies monotonic sequence IDs;
 * no timestamps, persistence, threads, syscalls, or console ABI are assumed.
 * Not thread-safe: serialize access in the owning runtime.
 */
class EventLog final {
public:
    void append(std::uint64_t sequence, EventLevel level, EventCode code,
                std::string_view message) noexcept;
    std::size_t size() const noexcept;
    bool read_oldest(std::size_t offset, EventRecord& out) const noexcept;
    void clear() noexcept;
private:
    std::array<EventRecord, kEventLogCapacity> records_{};
    std::size_t next_{0};
    std::size_t size_{0};
};

} // namespace vh
