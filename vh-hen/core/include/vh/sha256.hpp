#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace vh {

// Incremental SHA-256 for bounded-memory hashing of caller-supplied byte chunks.
// update() returns false after finalize() or if the byte counter would overflow.
class Sha256Context {
public:
    Sha256Context() noexcept;
    bool update(std::string_view chunk) noexcept;
    // Finalization is idempotent; repeated calls return the same lowercase digest.
    std::string finalize();

private:
    void transform(const std::uint8_t* block) noexcept;

    std::array<std::uint32_t, 8> state_{};
    std::array<std::uint8_t, 64> buffer_{};
    std::size_t buffered_{0};
    std::uint64_t total_bytes_{0};
    bool finalized_{false};
    std::string digest_;
};

// Computes SHA-256 over the exact byte sequence in data.
std::string sha256_hex(std::string_view data);

// Constant-time comparison for a 64-character hexadecimal SHA-256 digest.
// Hexadecimal input is case-insensitive; malformed lengths/characters fail.
bool sha256_matches_hex(std::string_view actual_digest,
                        std::string_view expected_digest) noexcept;

} // namespace vh
