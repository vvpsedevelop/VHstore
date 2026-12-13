#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vh/system_diagnostics.hpp"
#include <cassert>
#include <cstring>
namespace { struct Fixture { vh::NetworkStatus status{}; bool ok{true}; }; bool read_network(void* p,vh::NetworkStatus& out) noexcept { auto& f=*static_cast<Fixture*>(p); if(!f.ok)return false; out=f.status; return true; } }
int main(){ vh::ServiceManager manager; vh::EventLog log; vh::SystemDiagnosticsSnapshot snap{}; Fixture f{}; f.status.state=vh::NetworkLinkState::Connected; std::strcpy(f.status.ipv4,"192.168.0.9"); vh::NetworkDiagnosticsProvider provider{read_network,&f};
 assert(vh::capture_system_diagnostics(vh::RuntimeState::Prepared,manager,log,&provider,snap)); assert(snap.runtime.runtime_state==vh::RuntimeState::Prepared); assert(snap.network.state==vh::NetworkLinkState::Connected);
 char output[768]{}; std::size_t written=0; assert(vh::format_system_diagnostics(snap,output,sizeof(output),written)); assert(written==std::strlen(output)); assert(std::strstr(output,"runtime_state=prepared\\n")!=nullptr); assert(std::strstr(output,"network_state=connected\\n")!=nullptr); assert(std::strstr(output,"network_ipv4=192.168.0.9\\n")!=nullptr);
 assert(vh::capture_system_diagnostics(vh::RuntimeState::Dormant,manager,log,nullptr,snap)); assert(snap.network.state==vh::NetworkLinkState::Unavailable);
 f.ok=false; assert(!vh::capture_system_diagnostics(vh::RuntimeState::Active,manager,log,&provider,snap));
 char tiny[16]="occupied"; written=42; assert(!vh::format_system_diagnostics(snap,tiny,sizeof(tiny),written)); assert(written==0&&tiny[0]=='\\0'); return 0; }
