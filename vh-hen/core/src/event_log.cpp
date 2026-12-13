#include "vh/event_log.hpp"
#include <algorithm>

namespace vh {

void EventLog::append(std::uint64_t sequence, EventLevel level, EventCode code,
                      std::string_view message) noexcept {
    EventRecord& record = records_[next_];
    record = {};
    record.sequence = sequence;
    record.level = level;
    record.code = code;
    const std::size_t length = std::min(message.size(), kEventMessageCapacity - 1);
    for (std::size_t i = 0; i < length; ++i) {
        const unsigned char ch = static_cast<unsigned char>(message[i]);
        record.message[i] = (ch >= 0x20 && ch <= 0x7e) ? static_cast<char>(ch) : '?';
    }
    record.message[length] = '\0';
    next_ = (next_ + 1) % kEventLogCapacity;
    if (size_ < kEventLogCapacity) ++size_;
}

std::size_t EventLog::size() const noexcept { return size_; }

bool EventLog::read_oldest(std::size_t offset, EventRecord& out) const noexcept {
    if (offset >= size_) return false;
    const std::size_t oldest = (next_ + kEventLogCapacity - size_) % kEventLogCapacity;
    out = records_[(oldest + offset) % kEventLogCapacity];
    return true;
}

void EventLog::clear() noexcept {
    records_ = {};
    next_ = 0;
    size_ = 0;
}

} // namespace vh
