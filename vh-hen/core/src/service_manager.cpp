#include "vh/service_manager.hpp"

namespace vh {
namespace {

bool valid_name(std::string_view name) noexcept {
    if (name.empty() || name.size() >= kServiceNameCapacity) return false;
    for (const char ch : name) {
        const bool valid = (ch >= 'a' && ch <= 'z') ||
                           (ch >= 'A' && ch <= 'Z') ||
                           (ch >= '0' && ch <= '9') ||
                           ch == '-' || ch == '_';
        if (!valid) return false;
    }
    return true;
}

} // namespace

ServiceResult ServiceManager::register_service(
    std::string_view name, const ServiceCallbacks& callbacks) noexcept {
    if (!valid_name(name) || callbacks.start == nullptr ||
        callbacks.stop == nullptr || callbacks.healthy == nullptr) {
        return ServiceResult::InvalidArgument;
    }
    if (count_ >= kMaxServices) return ServiceResult::CapacityExceeded;

    for (std::size_t i = 0; i < count_; ++i) {
        if (name == entries_[i].name.data()) return ServiceResult::DuplicateName;
    }

    Entry& entry = entries_[count_];
    for (std::size_t i = 0; i < name.size(); ++i) entry.name[i] = name[i];
    entry.name[name.size()] = '\0';
    entry.callbacks = callbacks;
    entry.state = ServiceState::Registered;
    ++count_;
    return ServiceResult::Ok;
}

ServiceResult ServiceManager::start_all() noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        Entry& entry = entries_[i];
        if (entry.state == ServiceState::Running) continue;
        if (entry.state == ServiceState::Failed) return ServiceResult::StartFailed;

        if (!entry.callbacks.start(entry.callbacks.context)) {
            entry.callbacks.stop(entry.callbacks.context);
            entry.state = ServiceState::Failed;
            for (std::size_t rollback = i; rollback > 0; --rollback) {
                Entry& prior = entries_[rollback - 1];
                if (prior.state == ServiceState::Running) {
                    prior.callbacks.stop(prior.callbacks.context);
                    prior.state = ServiceState::Stopped;
                }
            }
            return ServiceResult::StartFailed;
        }
        entry.state = ServiceState::Running;
    }
    return ServiceResult::Ok;
}

void ServiceManager::stop_all() noexcept {
    for (std::size_t i = count_; i > 0; --i) {
        Entry& entry = entries_[i - 1];
        if (entry.state == ServiceState::Running) {
            entry.state = ServiceState::Stopped;
            entry.callbacks.stop(entry.callbacks.context);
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
            for (std::size_t rollback = count_; rollback > i + 1; --rollback) {
                Entry& later = entries_[rollback - 1];
                if (later.state == ServiceState::Running) {
                    later.callbacks.stop(later.callbacks.context);
                    later.state = ServiceState::Stopped;
                }
            }
            return ServiceResult::StartFailed;
        }
    }
    return ServiceResult::Ok;
}

std::size_t ServiceManager::count() const noexcept {
    return count_;
}

bool ServiceManager::get_info(std::size_t index, ServiceInfo& out) const noexcept {
    if (index >= count_) return false;
    const Entry& entry = entries_[index];
    for (std::size_t i = 0; i < kServiceNameCapacity; ++i) {
        out.name[i] = entry.name[i];
    }
    out.state = entry.state;
    return true;
}

} // namespace vh
