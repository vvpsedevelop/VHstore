#include "vh/service_manager.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>

namespace {
struct FakeService {
    bool start_ok{true};
    bool healthy{true};
    int starts{0};
    int stops{0};
};

bool start_service(void* context) noexcept {
    auto& service = *static_cast<FakeService*>(context);
    ++service.starts;
    return service.start_ok;
}
void stop_service(void* context) noexcept {
    ++static_cast<FakeService*>(context)->stops;
}
bool health_service(void* context) noexcept {
    return static_cast<FakeService*>(context)->healthy;
}
vh::ServiceCallbacks callbacks(FakeService& service) {
    return {start_service, stop_service, health_service, &service};
}
}

int main() {
    using namespace vh;
    ServiceManager manager;
    FakeService network;
    FakeService diagnostics;

    assert(manager.register_service("network", callbacks(network)) == ServiceResult::Ok);
    assert(manager.register_service("network", callbacks(network)) == ServiceResult::DuplicateName);
    assert(manager.register_service("diagnostics", callbacks(diagnostics)) == ServiceResult::Ok);
    assert(manager.register_service("", callbacks(network)) == ServiceResult::InvalidArgument);
    assert(manager.register_service("bad/name", callbacks(network)) == ServiceResult::InvalidArgument);
    assert(manager.count() == 2);

    assert(manager.start_all() == ServiceResult::Ok);
    assert(network.starts == 1 && diagnostics.starts == 1);
    ServiceInfo info{};
    assert(manager.get_info(0, info));
    assert(std::strcmp(info.name, "network") == 0);
    assert(info.state == ServiceState::Running);
    assert(!manager.get_info(kMaxServices, info));
    assert(manager.poll_health() == ServiceResult::Ok);

    manager.stop_all();
    assert(network.stops == 1 && diagnostics.stops == 1);
    assert(manager.get_info(0, info) && info.state == ServiceState::Stopped);

    ServiceManager rollback;
    FakeService first;
    FakeService second;
    second.start_ok = false;
    assert(rollback.register_service("first", callbacks(first)) == ServiceResult::Ok);
    assert(rollback.register_service("second", callbacks(second)) == ServiceResult::Ok);
    assert(rollback.start_all() == ServiceResult::StartFailed);
    assert(first.stops == 1);
    assert(second.stops == 1); // failed start receives cleanup callback
    assert(rollback.get_info(0, info) && info.state == ServiceState::Stopped);
    assert(rollback.get_info(1, info) && info.state == ServiceState::Failed);

    ServiceManager health;
    FakeService unstable;
    FakeService dependent;
    assert(health.register_service("unstable", callbacks(unstable)) == ServiceResult::Ok);
    assert(health.register_service("dependent", callbacks(dependent)) == ServiceResult::Ok);
    assert(health.start_all() == ServiceResult::Ok);
    unstable.healthy = false;
    assert(health.poll_health() == ServiceResult::StartFailed);
    assert(unstable.stops == 1);
    assert(dependent.stops == 1);
    assert(health.get_info(0, info) && info.state == ServiceState::Failed);
    assert(health.get_info(1, info) && info.state == ServiceState::Stopped);

    ServiceManager full;
    FakeService slots[kMaxServices + 1];
    for (std::size_t i = 0; i < kMaxServices; ++i) {
        const char* names[] = {"svc0","svc1","svc2","svc3","svc4","svc5","svc6","svc7"};
        assert(full.register_service(names[i], callbacks(slots[i])) == ServiceResult::Ok);
    }
    assert(full.register_service("overflow", callbacks(slots[kMaxServices])) == ServiceResult::CapacityExceeded);

    ServiceManager individual;
    FakeService on_demand;
    FakeService later;
    assert(individual.register_service("on_demand", callbacks(on_demand)) == ServiceResult::Ok);
    assert(individual.register_service("later", callbacks(later)) == ServiceResult::Ok);
    assert(individual.start_one("missing") == ServiceResult::NotFound);
    assert(individual.start_one("on_demand") == ServiceResult::Ok);
    assert(individual.start_one("on_demand") == ServiceResult::Ok);
    assert(on_demand.starts == 1);
    assert(individual.stop_one("on_demand") == ServiceResult::Ok);
    assert(individual.stop_one("on_demand") == ServiceResult::Ok);
    assert(on_demand.stops == 1);
    assert(individual.stop_one("missing") == ServiceResult::NotFound);
    assert(individual.start_all() == ServiceResult::Ok);
    assert(on_demand.starts == 2 && later.starts == 1);

    ServiceManager partial;
    FakeService failed_first;
    FakeService still_running;
    failed_first.start_ok = false;
    assert(partial.register_service("failed_first", callbacks(failed_first)) == ServiceResult::Ok);
    assert(partial.register_service("still_running", callbacks(still_running)) == ServiceResult::Ok);
    assert(partial.start_one("failed_first") == ServiceResult::StartFailed);
    assert(partial.start_one("still_running") == ServiceResult::Ok);
    assert(partial.start_all() == ServiceResult::StartFailed);
    assert(still_running.stops == 1);
    return 0;
}
