#pragma once
#include "vh/service_manager.hpp"
#include <string_view>
namespace vh {
enum class ServiceOperation : std::uint8_t { Start = 0, Stop = 1, Restart = 2, Inspect = 3 };
struct ServiceControlResult {
    ServiceOperation operation{ServiceOperation::Inspect};
    ServiceResult result{ServiceResult::InvalidArgument};
    ServiceInfo info{};
    bool has_info{false};
};
ServiceControlResult execute_service_operation(ServiceManager& manager,
                                                ServiceOperation operation,
                                                std::string_view service_name) noexcept;
} // namespace vh
