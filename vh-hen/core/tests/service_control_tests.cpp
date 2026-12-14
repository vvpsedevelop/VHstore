#include "vh/service_control.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
namespace {
struct Probe { bool start_ok{true}; bool running{false}; unsigned starts{0}; unsigned stops{0}; };
bool start(void* p) noexcept { auto& x=*static_cast<Probe*>(p); ++x.starts; x.running=x.start_ok; return x.start_ok; }
void stop(void* p) noexcept { auto& x=*static_cast<Probe*>(p); ++x.stops; x.running=false; }
bool healthy(void* p) noexcept { return static_cast<Probe*>(p)->running; }
}
int main() {
    using namespace vh;
    ServiceManager manager;
    Probe probe;
    assert(manager.register_service("network", {start,stop,healthy,&probe}) == ServiceResult::Ok);
    auto r = execute_service_operation(manager, ServiceOperation::Inspect, "network");
    assert(r.result == ServiceResult::Ok && r.has_info && r.info.state == ServiceState::Registered);
    r = execute_service_operation(manager, ServiceOperation::Start, "network");
    assert(r.result == ServiceResult::Ok && r.info.state == ServiceState::Running && probe.starts == 1);
    r = execute_service_operation(manager, ServiceOperation::Restart, "network");
    assert(r.result == ServiceResult::Ok && r.info.state == ServiceState::Running);
    assert(probe.starts == 2 && probe.stops == 1);
    r = execute_service_operation(manager, ServiceOperation::Stop, "network");
    assert(r.result == ServiceResult::Ok && r.info.state == ServiceState::Stopped && !probe.running);
    probe.start_ok = false;
    r = execute_service_operation(manager, ServiceOperation::Start, "network");
    assert(r.result == ServiceResult::StartFailed && r.info.state == ServiceState::Failed);
    const unsigned starts = probe.starts;
    r = execute_service_operation(manager, ServiceOperation::Restart, "network");
    assert(r.result == ServiceResult::StartFailed && probe.starts == starts);
    r = execute_service_operation(manager, ServiceOperation::Inspect, "missing");
    assert(r.result == ServiceResult::NotFound && !r.has_info);
    r = execute_service_operation(manager, static_cast<ServiceOperation>(99), "network");
    assert(r.result == ServiceResult::InvalidArgument && !r.has_info);
    r = execute_service_operation(manager, ServiceOperation::Inspect, "");
    assert(r.result == ServiceResult::InvalidArgument);
    return 0;
}
