#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vh/runtime_diagnostics.hpp"
#include <cassert>
#include <cstring>
int main() {
    vh::RuntimeStatusSnapshot snapshot{};
    snapshot.runtime_state = vh::RuntimeState::Active;
    snapshot.service_count = 2;
    snapshot.services[0].name[0]='n'; snapshot.services[0].name[1]='e'; snapshot.services[0].name[2]='t';
    snapshot.services[0].name[3]='\0'; snapshot.services[0].state=vh::ServiceState::Running;
    snapshot.services[1].name[0]='d'; snapshot.services[1].name[1]='i'; snapshot.services[1].name[2]='s';
    snapshot.services[1].name[3]='k'; snapshot.services[1].name[4]='\0'; snapshot.services[1].state=vh::ServiceState::Failed;
    snapshot.running_services = 1;
    snapshot.failed_services = 1;
    snapshot.inactive_services = 0;
    snapshot.event_count = 4;
    snapshot.has_latest_event = true;
    snapshot.latest_event_sequence = 19;
    snapshot.latest_event_level = vh::EventLevel::Error;
    snapshot.latest_event_code = vh::EventCode::ServiceFailed;
    char output[512]{};
    std::size_t written = 0;
    assert(vh::format_runtime_diagnostics(snapshot, output, sizeof(output), written));
    assert(written == std::strlen(output));
    assert(std::strstr(output, "format_version=2\n") != nullptr);
    assert(std::strstr(output, "runtime_state=active\n") != nullptr);
    assert(std::strstr(output, "services_failed=1\n") != nullptr);
    assert(std::strstr(output, "service.0.name=net\n") != nullptr);
    assert(std::strstr(output, "service.0.state=running\n") != nullptr);
    assert(std::strstr(output, "service.1.name=disk\n") != nullptr);
    assert(std::strstr(output, "service.1.state=failed\n") != nullptr);
    assert(std::strstr(output, "latest_event_sequence=19\n") != nullptr);
    assert(std::strstr(output, "latest_event_level=error\n") != nullptr);
    char tiny[8] = "dirty";
    written = 99;
    assert(!vh::format_runtime_diagnostics(snapshot, tiny, sizeof(tiny), written));
    assert(written == 0 && tiny[0] == '\0');
    assert(!vh::format_runtime_diagnostics(snapshot, nullptr, 0, written));
    assert(written == 0);
    vh::RuntimeStatusSnapshot empty{};
    assert(vh::format_runtime_diagnostics(empty, output, sizeof(output), written));
    assert(std::strstr(output, "latest_event=none\n") != nullptr);
    empty.service_count=vh::kMaxServices+1;
    assert(!vh::format_runtime_diagnostics(empty, output, sizeof(output), written));
    assert(written==0 && output[0]=='\0');
    empty={}; empty.service_count=1;
    empty.services[0].name[0]='x'; empty.services[0].name[1]='\n'; empty.services[0].name[2]='\0';
    assert(!vh::format_runtime_diagnostics(empty, output, sizeof(output), written));
    assert(written==0 && output[0]=='\0');
    return 0;
}
