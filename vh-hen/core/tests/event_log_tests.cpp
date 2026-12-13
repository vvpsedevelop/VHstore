#include "vh/event_log.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <string>

int main() {
    using namespace vh;
    EventLog log;
    EventRecord record{};
    assert(log.size() == 0);
    assert(!log.read_oldest(0, record));
    log.append(1, EventLevel::Info, EventCode::RuntimePrepared, "prepared");
    log.append(2, EventLevel::Warning, EventCode::FeatureGateDenied, "denied");
    assert(log.size() == 2);
    assert(log.read_oldest(0, record) && record.sequence == 1);
    assert(std::strcmp(record.message, "prepared") == 0);
    assert(log.read_oldest(1, record) && record.sequence == 2);
    assert(record.level == EventLevel::Warning);
    for (std::uint64_t i = 3; i <= 70; ++i)
        log.append(i, EventLevel::Info, EventCode::ServiceStarted, "service");
    assert(log.size() == kEventLogCapacity);
    assert(log.read_oldest(0, record) && record.sequence == 7);
    assert(log.read_oldest(kEventLogCapacity - 1, record) && record.sequence == 70);
    assert(!log.read_oldest(kEventLogCapacity, record));
    const std::string long_message(kEventMessageCapacity + 30, 'x');
    log.append(71, EventLevel::Error, EventCode::RuntimeFailed, long_message);
    assert(log.read_oldest(kEventLogCapacity - 1, record));
    assert(std::strlen(record.message) == kEventMessageCapacity - 1);
    log.clear();
    assert(log.size() == 0);
    assert(!log.read_oldest(0, record));
    return 0;
}
