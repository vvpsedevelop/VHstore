#include "vh/runtime_status.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
namespace {
struct Service { bool ok{true}; bool running{false}; };
bool start(void* p) noexcept { auto& s=*static_cast<Service*>(p); s.running=s.ok; return s.ok; }
void stop(void* p) noexcept { static_cast<Service*>(p)->running=false; }
bool healthy(void* p) noexcept { return static_cast<Service*>(p)->running; }
vh::ServiceCallbacks callbacks(Service& s) { return {start,stop,healthy,&s}; }
}
int main() {
    using namespace vh;
    ServiceManager manager;
    EventLog log;
    Service good, bad; bad.ok=false;
    assert(manager.register_service("network",callbacks(good))==ServiceResult::Ok);
    assert(manager.register_service("storage",callbacks(bad))==ServiceResult::Ok);
    manager.set_event_log(&log);
    assert(manager.start_all()==ServiceResult::StartFailed);
    RuntimeStatusSnapshot snapshot{};
    assert(capture_runtime_status(RuntimeState::Failed,manager,log,snapshot));
    assert(snapshot.runtime_state==RuntimeState::Failed);
    assert(snapshot.service_count==2);
    assert(snapshot.services[0].state==ServiceState::Stopped);
    assert(std::strcmp(snapshot.services[0].name,"network")==0);
    assert(snapshot.services[1].state==ServiceState::Failed);
    assert(std::strcmp(snapshot.services[1].name,"storage")==0);
    assert(snapshot.running_services==0);
    assert(snapshot.failed_services==1);
    assert(snapshot.inactive_services==1);
    assert(snapshot.event_count==3);
    assert(snapshot.has_latest_event);
    assert(snapshot.latest_event_sequence==3);
    assert(snapshot.latest_event_code==EventCode::ServiceStopped);
    EventLog empty;
    RuntimeStatusSnapshot empty_snapshot{};
    assert(capture_runtime_status(RuntimeState::Dormant,manager,empty,empty_snapshot));
    assert(empty_snapshot.service_count==2);
    assert(empty_snapshot.failed_services==1);
    assert(empty_snapshot.event_count==0);
    assert(!empty_snapshot.has_latest_event);
    return 0;
}
