#include "vh/service_manager.hpp"
namespace vh {
namespace {
bool valid_name(std::string_view name) noexcept {
    if (name.empty() || name.size() >= kServiceNameCapacity) return false;
    for (const char ch : name) {
        const bool valid = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                           (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        if (!valid) return false;
    }
    return true;
}
}
void ServiceManager::set_event_log(EventLog* log) noexcept { event_log_ = log; }
void ServiceManager::record_event(EventLevel level, EventCode code, const Entry& entry) noexcept {
    if (event_log_ == nullptr) return;
    event_log_->append(next_event_sequence_++, level, code, std::string_view(entry.name.data()));
}
ServiceResult ServiceManager::register_service(std::string_view name, const ServiceCallbacks& callbacks) noexcept {
    if (!valid_name(name) || callbacks.start == nullptr || callbacks.stop == nullptr || callbacks.healthy == nullptr)
        return ServiceResult::InvalidArgument;
    if (count_ >= kMaxServices) return ServiceResult::CapacityExceeded;
    for (std::size_t i = 0; i < count_; ++i)
        if (name == entries_[i].name.data()) return ServiceResult::DuplicateName;
    Entry& entry = entries_[count_];
    for (std::size_t i = 0; i < name.size(); ++i) entry.name[i] = name[i];
    entry.name[name.size()] = '\0';
    entry.callbacks = callbacks;
    entry.state = ServiceState::Registered;
    ++count_;
    return ServiceResult::Ok;
}
ServiceResult ServiceManager::start_one(std::string_view name) noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        Entry& entry = entries_[i];
        if (name != entry.name.data()) continue;
        if (entry.state == ServiceState::Running) return ServiceResult::Ok;
        if (entry.state == ServiceState::Failed) return ServiceResult::StartFailed;
        if (!entry.callbacks.start(entry.callbacks.context)) {
            entry.callbacks.stop(entry.callbacks.context);
            entry.state = ServiceState::Failed;
            record_event(EventLevel::Error, EventCode::ServiceFailed, entry);
            return ServiceResult::StartFailed;
        }
        entry.state = ServiceState::Running;
        record_event(EventLevel::Info, EventCode::ServiceStarted, entry);
        return ServiceResult::Ok;
    }
    return ServiceResult::NotFound;
}
ServiceResult ServiceManager::stop_one(std::string_view name) noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        Entry& entry = entries_[i];
        if (name != entry.name.data()) continue;
        if (entry.state == ServiceState::Running) {
            entry.callbacks.stop(entry.callbacks.context);
            entry.state = ServiceState::Stopped;
            record_event(EventLevel::Info, EventCode::ServiceStopped, entry);
        }
        return ServiceResult::Ok;
    }
    return ServiceResult::NotFound;
}
ServiceResult ServiceManager::start_all() noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        if (entries_[i].state == ServiceState::Failed) {
            stop_all();
            return ServiceResult::StartFailed;
        }
    }
    for (std::size_t i = 0; i < count_; ++i) {
        Entry& entry = entries_[i];
        if (entry.state == ServiceState::Running) continue;
        if (entry.state == ServiceState::Failed) return ServiceResult::StartFailed;
        if (!entry.callbacks.start(entry.callbacks.context)) {
            entry.callbacks.stop(entry.callbacks.context);
            entry.state = ServiceState::Failed;
            record_event(EventLevel::Error, EventCode::ServiceFailed, entry);
            for (std::size_t rollback = i; rollback > 0; --rollback) {
                Entry& prior = entries_[rollback - 1];
                if (prior.state == ServiceState::Running) {
                    prior.callbacks.stop(prior.callbacks.context);
                    prior.state = ServiceState::Stopped;
                    record_event(EventLevel::Warning, EventCode::ServiceStopped, prior);
                }
            }
            return ServiceResult::StartFailed;
        }
        entry.state = ServiceState::Running;
        record_event(EventLevel::Info, EventCode::ServiceStarted, entry);
    }
    return ServiceResult::Ok;
}
void ServiceManager::stop_all() noexcept {
    for (std::size_t i = count_; i > 0; --i) {
        Entry& entry = entries_[i - 1];
        if (entry.state == ServiceState::Running) {
            entry.state = ServiceState::Stopped;
            entry.callbacks.stop(entry.callbacks.context);
            record_event(EventLevel::Info, EventCode::ServiceStopped, entry);
        }
    }
}
ServiceResult ServiceManager::poll_health() noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        Entry& entry = entries_[i];
        if (entry.state != ServiceState::Running) continue;
        if (!entry.callbacks.healthy(entry.callbacks.context)) {
            entry.callbacks.stop(entry.callbacks.context);
            entry.state = ServiceState::Failed;
            record_event(EventLevel::Error, EventCode::HealthCheckFailed, entry);
            for (std::size_t rollback = count_; rollback > 0; --rollback) {
                Entry& other = entries_[rollback - 1];
                if (other.state == ServiceState::Running) {
                    other.callbacks.stop(other.callbacks.context);
                    other.state = ServiceState::Stopped;
                    record_event(EventLevel::Warning, EventCode::ServiceStopped, other);
                }
            }
            return ServiceResult::StartFailed;
        }
    }
    return ServiceResult::Ok;
}
std::size_t ServiceManager::count() const noexcept { return count_; }
bool ServiceManager::get_info(std::size_t index, ServiceInfo& out) const noexcept {
    if (index >= count_) return false;
    const Entry& entry = entries_[index];
    for (std::size_t i = 0; i < kServiceNameCapacity; ++i) out.name[i] = entry.name[i];
    out.state = entry.state;
    return true;
}
} // namespace vh
