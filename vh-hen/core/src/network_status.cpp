#include "vh/network_status.hpp"
namespace vh {
namespace {
bool bounded_length(const char* text, std::size_t capacity, std::size_t& length) noexcept { if (text == nullptr) return false; for (length = 0; length < capacity; ++length) if (text[length] == '\0') return true; return false; }
bool empty_text(const char* text, std::size_t capacity) noexcept { std::size_t length = 0; return bounded_length(text, capacity, length) && length == 0; }
bool valid_optional_ipv4(const char* text, std::size_t capacity) noexcept { return empty_text(text, capacity) || is_valid_ipv4_text(text, capacity); }
bool valid_state(NetworkLinkState state) noexcept { switch (state) { case NetworkLinkState::Unavailable: case NetworkLinkState::Disconnected: case NetworkLinkState::Connecting: case NetworkLinkState::Connected: case NetworkLinkState::Error: return true; } return false; }
}
bool is_valid_ipv4_text(const char* address, std::size_t capacity) noexcept {
 std::size_t length=0; if (!bounded_length(address,capacity,length)||length==0||length>15) return false;
 unsigned octet=0,digits=0,parts=0;
 for (std::size_t i=0;i<length;++i) { const char ch=address[i]; if(ch>='0'&&ch<='9'){octet=octet*10U+static_cast<unsigned>(ch-'0');if(++digits>3||octet>255U)return false;} else if(ch=='.'){if(digits==0||parts>=3)return false;++parts;digits=0;octet=0;} else return false; }
 return digits!=0&&parts==3;
}
bool capture_network_status(const NetworkDiagnosticsProvider& provider, NetworkStatus& out) noexcept {
 out=NetworkStatus{}; if(provider.read_status==nullptr)return false; NetworkStatus candidate{};
 if(!provider.read_status(provider.context,candidate)||!valid_state(candidate.state))return false;
 if(!valid_optional_ipv4(candidate.ipv4,sizeof(candidate.ipv4))||!valid_optional_ipv4(candidate.gateway,sizeof(candidate.gateway))||!valid_optional_ipv4(candidate.dns_primary,sizeof(candidate.dns_primary))||!valid_optional_ipv4(candidate.dns_secondary,sizeof(candidate.dns_secondary)))return false;
 if(candidate.state==NetworkLinkState::Connected&&empty_text(candidate.ipv4,sizeof(candidate.ipv4)))return false;
 if(candidate.state!=NetworkLinkState::Connected&&(!empty_text(candidate.ipv4,sizeof(candidate.ipv4))||!empty_text(candidate.gateway,sizeof(candidate.gateway))||!empty_text(candidate.dns_primary,sizeof(candidate.dns_primary))||!empty_text(candidate.dns_secondary,sizeof(candidate.dns_secondary))))return false;
 out=candidate; return true;
}
} // namespace vh
