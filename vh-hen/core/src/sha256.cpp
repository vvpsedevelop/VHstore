#include "vh/sha256.hpp"

#include <array>
#include <limits>

namespace vh {
namespace {
constexpr std::array<std::uint32_t, 64> k = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};
constexpr std::uint32_t rotr(std::uint32_t x, unsigned n) noexcept {
    return (x >> n) | (x << (32u - n));
}
constexpr char hex_digit(unsigned value) noexcept {
    return "0123456789abcdef"[value & 0x0fu];
}
int hex_value(char c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
}

Sha256Context::Sha256Context() noexcept
    : state_{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
             0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u} {}

void Sha256Context::transform(const std::uint8_t* block) noexcept {
    std::array<std::uint32_t, 64> w{};
    for (std::size_t i = 0; i < 16u; ++i) {
        const std::size_t p = i * 4u;
        w[i] = (static_cast<std::uint32_t>(block[p]) << 24u) |
               (static_cast<std::uint32_t>(block[p + 1u]) << 16u) |
               (static_cast<std::uint32_t>(block[p + 2u]) << 8u) |
               static_cast<std::uint32_t>(block[p + 3u]);
    }
    for (std::size_t i = 16u; i < 64u; ++i) {
        const auto s0 = rotr(w[i-15u],7u) ^ rotr(w[i-15u],18u) ^ (w[i-15u] >> 3u);
        const auto s1 = rotr(w[i-2u],17u) ^ rotr(w[i-2u],19u) ^ (w[i-2u] >> 10u);
        w[i] = w[i-16u] + s0 + w[i-7u] + s1;
    }
    auto a=state_[0], b=state_[1], c=state_[2], d=state_[3];
    auto e=state_[4], f=state_[5], g=state_[6], h=state_[7];
    for (std::size_t i = 0; i < 64u; ++i) {
        const auto s1 = rotr(e,6u) ^ rotr(e,11u) ^ rotr(e,25u);
        const auto ch = (e & f) ^ ((~e) & g);
        const auto t1 = h + s1 + ch + k[i] + w[i];
        const auto s0 = rotr(a,2u) ^ rotr(a,13u) ^ rotr(a,22u);
        const auto maj = (a & b) ^ (a & c) ^ (b & c);
        const auto t2 = s0 + maj;
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    state_[0]+=a; state_[1]+=b; state_[2]+=c; state_[3]+=d;
    state_[4]+=e; state_[5]+=f; state_[6]+=g; state_[7]+=h;
}

bool Sha256Context::update(std::string_view chunk) noexcept {
    constexpr std::uint64_t max_bytes = std::numeric_limits<std::uint64_t>::max() / 8u;
    if (finalized_ || total_bytes_ > max_bytes ||
        chunk.size() > max_bytes - total_bytes_)
        return false;
    total_bytes_ += static_cast<std::uint64_t>(chunk.size());
    std::size_t offset = 0;
    if (buffered_ != 0u) {
        const auto take = (chunk.size() < 64u - buffered_) ? chunk.size() : 64u - buffered_;
        for (std::size_t i = 0; i < take; ++i)
            buffer_[buffered_ + i] = static_cast<std::uint8_t>(static_cast<unsigned char>(chunk[i]));
        buffered_ += take;
        offset += take;
        if (buffered_ == 64u) {
            transform(buffer_.data());
            buffered_ = 0u;
        }
    }
    while (chunk.size() - offset >= 64u) {
        std::array<std::uint8_t, 64> block{};
        for (std::size_t i = 0; i < 64u; ++i)
            block[i] = static_cast<std::uint8_t>(static_cast<unsigned char>(chunk[offset + i]));
        transform(block.data());
        offset += 64u;
    }
    while (offset < chunk.size())
        buffer_[buffered_++] = static_cast<std::uint8_t>(static_cast<unsigned char>(chunk[offset++]));
    return true;
}

std::string Sha256Context::finalize() {
    if (finalized_) return digest_;
    const std::uint64_t bit_length = total_bytes_ * 8u;
    buffer_[buffered_++] = 0x80u;
    if (buffered_ > 56u) {
        while (buffered_ < 64u) buffer_[buffered_++] = 0u;
        transform(buffer_.data());
        buffered_ = 0u;
    }
    while (buffered_ < 56u) buffer_[buffered_++] = 0u;
    for (int shift = 56; shift >= 0; shift -= 8)
        buffer_[buffered_++] = static_cast<std::uint8_t>((bit_length >> shift) & 0xffu);
    transform(buffer_.data());

    digest_.reserve(64u);
    for (const auto word : state_) {
        for (int shift = 28; shift >= 0; shift -= 4)
            digest_.push_back(hex_digit(word >> static_cast<unsigned>(shift)));
    }
    finalized_ = true;
    return digest_;
}

std::string sha256_hex(std::string_view data) {
    Sha256Context context;
    (void)context.update(data);
    return context.finalize();
}

bool sha256_matches_hex(std::string_view actual, std::string_view expected) noexcept {
    if (actual.size() != 64u || expected.size() != 64u) return false;
    unsigned difference = 0u;
    for (std::size_t i = 0; i < 64u; ++i) {
        const int a = hex_value(actual[i]);
        const int b = hex_value(expected[i]);
        difference |= static_cast<unsigned>((a < 0 || b < 0) ? 1 : (a ^ b));
    }
    return difference == 0u;
}

} // namespace vh
