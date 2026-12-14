#include "vh/service_manager.hpp"
#include <new>
namespace {
bool start(void *) noexcept { return true; }
void stop(void *) noexcept {}
bool healthy(void *) noexcept { return true; }
}
extern "C" void *vh_test_create_manager(void) {
    auto *manager = new (std::nothrow) vh::ServiceManager();
    if (manager == nullptr) return nullptr;
    if (manager->register_service("network", {start, stop, healthy, nullptr}) != vh::ServiceResult::Ok) { delete manager; return nullptr; }
    return manager;
}
extern "C" void vh_test_destroy_manager(void *manager) { delete static_cast<vh::ServiceManager *>(manager); }
