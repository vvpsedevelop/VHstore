#include "vh/service_manager.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
namespace {
struct FakeService { bool start_ok{true}; bool healthy{true}; int starts{0}; int stops{0}; };
bool start_service(void* p) noexcept { auto& s = *static_cast<FakeService*>(p); ++s.starts; return s.start_ok; }
void stop_service(void* p) noexcept { ++static_cast<FakeService*>(p)->stops; }
bool health_service(void* p) noexcept { return static_cast<FakeService*>(p)->healthy; }
vh::ServiceCallbacks callbacks(FakeService& s) { return {start_service, stop_service, health_service, &s}; }
}
int main() {
    using namespace vh;
    ServiceManager manager; FakeService network, diagnostics;
    assert(manager.register_service("network", callbacks(network)) == ServiceResult::Ok);
    assert(manager.register_service("network", callbacks(network)) == ServiceResult::DuplicateName);
    assert(manager.register_service("diagnostics", callbacks(diagnostics)) == ServiceResult::Ok);
    assert(manager.register_service("", callbacks(network)) == ServiceResult::InvalidArgument);
    assert(manager.register_service("bad/name", callbacks(network)) == ServiceResult::InvalidArgument);
    assert(manager.count() == 2);
    assert(manager.start_all() == ServiceResult::Ok);
    assert(network.starts == 1 && diagnostics.starts == 1);
    ServiceInfo info{}; assert(manager.get_info(0, info)); assert(std::strcmp(info.name, "network") == 0);
    assert(info.state == ServiceState::Running); assert(!manager.get_info(kMaxServices, info));
    assert(manager.poll_health() == ServiceResult::Ok);
    manager.stop_all(); assert(network.stops == 1 && diagnostics.stops == 1);
    assert(manager.get_info(0, info) && info.state == ServiceState::Stopped);

    ServiceManager rollback; FakeService first, second; second.start_ok = false;
    assert(rollback.register_service("first", callbacks(first)) == ServiceResult::Ok);
    assert(rollback.register_service("second", callbacks(second)) == ServiceResult::Ok);
    assert(rollback.start_all() == ServiceResult::StartFailed);
    assert(first.stops == 1 && second.stops == 1);
    assert(rollback.get_info(0, info) && info.state == ServiceState::Stopped);
    assert(rollback.get_info(1, info) && info.state == ServiceState::Failed);

    ServiceManager health; FakeService unstable, dependent;
    assert(health.register_service("unstable", callbacks(unstable)) == ServiceResult::Ok);
    assert(health.register_service("dependent", callbacks(dependent)) == ServiceResult::Ok);
    assert(health.start_all() == ServiceResult::Ok); unstable.healthy = false;
    assert(health.poll_health() == ServiceResult::StartFailed);
    assert(unstable.stops == 1 && dependent.stops == 1);
    assert(health.get_info(0, info) && info.state == ServiceState::Failed);
    assert(health.get_info(1, info) && info.state == ServiceState::Stopped);

    ServiceManager full; FakeService slots[kMaxServices + 1];
    const char* names[] = {"svc0","svc1","svc2","svc3","svc4","svc5","svc6","svc7"};
    for (std::size_t i = 0; i < kMaxServices; ++i)
        assert(full.register_service(names[i], callbacks(slots[i])) == ServiceResult::Ok);
    assert(full.register_service("overflow", callbacks(slots[kMaxServices])) == ServiceResult::CapacityExceeded);

    ServiceManager individual; FakeService on_demand, later;
    assert(individual.register_service("on_demand", callbacks(on_demand)) == ServiceResult::Ok);
    assert(individual.register_service("later", callbacks(later)) == ServiceResult::Ok);
    assert(individual.start_one("missing") == ServiceResult::NotFound);
    assert(individual.start_one("on_demand") == ServiceResult::Ok);
    assert(individual.start_one("on_demand") == ServiceResult::Ok && on_demand.starts == 1);
    assert(individual.stop_one("on_demand") == ServiceResult::Ok);
    assert(individual.stop_one("on_demand") == ServiceResult::Ok && on_demand.stops == 1);
    assert(individual.stop_one("missing") == ServiceResult::NotFound);
    assert(individual.start_all() == ServiceResult::Ok && on_demand.starts == 2 && later.starts == 1);

    ServiceManager partial; FakeService failed_first, still_running; failed_first.start_ok = false;
    assert(partial.register_service("failed_first", callbacks(failed_first)) == ServiceResult::Ok);
    assert(partial.register_service("still_running", callbacks(still_running)) == ServiceResult::Ok);
    assert(partial.start_one("failed_first") == ServiceResult::StartFailed);
    assert(partial.start_one("still_running") == ServiceResult::Ok);
    assert(partial.start_all() == ServiceResult::StartFailed && still_running.stops == 1);

    EventLog event_log; ServiceManager observed; FakeService good, bad; bad.start_ok = false;
    observed.set_event_log(&event_log);
    assert(observed.register_service("network", callbacks(good)) == ServiceResult::Ok);
    assert(observed.register_service("storage", callbacks(bad)) == ServiceResult::Ok);
    assert(observed.start_all() == ServiceResult::StartFailed && event_log.size() == 3);
    EventRecord event{};
    assert(event_log.read_oldest(0, event) && event.sequence == 1 && event.code == EventCode::ServiceStarted);
    assert(std::strcmp(event.message, "network") == 0);
    assert(event_log.read_oldest(1, event) && event.sequence == 2 && event.code == EventCode::ServiceFailed);
    assert(std::strcmp(event.message, "storage") == 0);
    assert(event_log.read_oldest(2, event) && event.sequence == 3 && event.code == EventCode::ServiceStopped);
    assert(std::strcmp(event.message, "network") == 0);

    EventLog health_log; ServiceManager observed_health; FakeService failing_health;
    observed_health.set_event_log(&health_log);
    assert(observed_health.register_service("watchdog", callbacks(failing_health)) == ServiceResult::Ok);
    assert(observed_health.start_all() == ServiceResult::Ok);
    failing_health.healthy = false;
    assert(observed_health.poll_health() == ServiceResult::StartFailed && health_log.size() == 2);
    assert(health_log.read_oldest(1, event) && event.code == EventCode::HealthCheckFailed);
    assert(std::strcmp(event.message, "watchdog") == 0);
    return 0;
}
