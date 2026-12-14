#include "vh/service_control.hpp"
namespace vh {
namespace {
bool find_info(const ServiceManager& manager, std::string_view name, ServiceInfo& out) noexcept {
    for (std::size_t i = 0; i < manager.count(); ++i) {
        ServiceInfo candidate{};
        if (!manager.get_info(i, candidate)) return false;
        if (name == candidate.name) { out = candidate; return true; }
    }
    return false;
}
}
ServiceControlResult execute_service_operation(ServiceManager& manager,
                                                ServiceOperation operation,
                                                std::string_view service_name) noexcept {
    ServiceControlResult response{};
    response.operation = operation;
    if (service_name.empty()) return response;
    ServiceInfo before{};
    if (!find_info(manager, service_name, before)) {
        response.result = ServiceResult::NotFound;
        return response;
    }
    switch (operation) {
    case ServiceOperation::Start: response.result = manager.start_one(service_name); break;
    case ServiceOperation::Stop: response.result = manager.stop_one(service_name); break;
    case ServiceOperation::Restart:
        if (before.state == ServiceState::Failed) { response.result = ServiceResult::StartFailed; break; }
        if (before.state == ServiceState::Running) {
            response.result = manager.stop_one(service_name);
            if (response.result != ServiceResult::Ok) break;
        }
        response.result = manager.start_one(service_name);
        break;
    case ServiceOperation::Inspect: response.result = ServiceResult::Ok; break;
    default: response.result = ServiceResult::InvalidArgument; return response;
    }
    response.has_info = find_info(manager, service_name, response.info);
    if (!response.has_info && response.result == ServiceResult::Ok) response.result = ServiceResult::NotFound;
    return response;
}
} // namespace vh
