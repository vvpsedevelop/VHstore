#include "vh/service_control_c.h"
#include "vh/service_control.hpp"
#include <cstddef>
#include <cstring>
namespace {
vh_service_result convert_result(vh::ServiceResult value) noexcept { return static_cast<vh_service_result>(value); }
vh_service_state convert_state(vh::ServiceState value) noexcept { return static_cast<vh_service_state>(value); }
}
extern "C" vh_service_result vh_service_control_execute(void *manager, vh_service_operation operation, const char *service_name, vh_service_control_response *response) {
    if (manager == nullptr || service_name == nullptr || response == nullptr) return VH_SERVICE_RESULT_INVALID_ARGUMENT;
    if (operation < VH_SERVICE_OP_START || operation > VH_SERVICE_OP_INSPECT) return VH_SERVICE_RESULT_INVALID_ARGUMENT;
    const std::size_t length = std::strlen(service_name);
    if (length == 0U || length >= VH_SERVICE_CONTROL_NAME_CAPACITY) return VH_SERVICE_RESULT_INVALID_ARGUMENT;
    auto &service_manager = *static_cast<vh::ServiceManager *>(manager);
    const auto result = vh::execute_service_operation(service_manager, static_cast<vh::ServiceOperation>(operation), std::string_view(service_name, length));
    response->operation = operation;
    response->result = convert_result(result.result);
    response->has_info = result.has_info ? 1U : 0U;
    for (std::size_t i = 0; i < VH_SERVICE_CONTROL_NAME_CAPACITY; ++i) response->info.name[i] = result.info.name[i];
    response->info.state = convert_state(result.info.state);
    return response->result;
}
