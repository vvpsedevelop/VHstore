#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vh/network_status.hpp"
#include <cassert>
#include <cstring>
namespace { struct Fixture { vh::NetworkStatus status{}; bool succeeds{true}; }; bool read_fixture(void* context,vh::NetworkStatus& out) noexcept { auto& f=*static_cast<Fixture*>(context); if(!f.succeeds)return false; out=f.status; return true; } }
int main(){
 assert(vh::is_valid_ipv4_text("192.168.1.1",16)); assert(vh::is_valid_ipv4_text("0.0.0.0",16)); assert(!vh::is_valid_ipv4_text("256.1.1.1",16)); assert(!vh::is_valid_ipv4_text("192.168.1",16)); assert(!vh::is_valid_ipv4_text("1..2.3",16)); assert(!vh::is_valid_ipv4_text("1.2.3.4x",16));
 Fixture f{}; f.status.state=vh::NetworkLinkState::Connected; std::strcpy(f.status.ipv4,"192.168.0.20"); std::strcpy(f.status.gateway,"192.168.0.1"); std::strcpy(f.status.dns_primary,"1.1.1.1"); std::strcpy(f.status.dns_secondary,"8.8.8.8"); vh::NetworkDiagnosticsProvider p{read_fixture,&f}; vh::NetworkStatus out{};
 assert(vh::capture_network_status(p,out)); assert(out.state==vh::NetworkLinkState::Connected); assert(std::strcmp(out.ipv4,"192.168.0.20")==0);
 f.status.state=vh::NetworkLinkState::Disconnected; assert(!vh::capture_network_status(p,out)); assert(out.state==vh::NetworkLinkState::Unavailable);
 f.status=vh::NetworkStatus{}; f.status.state=vh::NetworkLinkState::Disconnected; assert(vh::capture_network_status(p,out));
 f.status.state=static_cast<vh::NetworkLinkState>(255); assert(!vh::capture_network_status(p,out));
 f.status.state=vh::NetworkLinkState::Connected; std::memset(f.status.ipv4,'7',sizeof(f.status.ipv4)); assert(!vh::capture_network_status(p,out));
 f.succeeds=false; assert(!vh::capture_network_status(p,out)); p.read_status=nullptr; assert(!vh::capture_network_status(p,out)); return 0;
}
