#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vh {

struct FirmwareVersion {
    std::uint16_t major{};
    std::uint16_t minor{};

    static std::optional<FirmwareVersion> parse(std::string_view text) noexcept;
    std::string to_string() const;

    friend bool operator==(const FirmwareVersion& a, const FirmwareVersion& b) noexcept {
        return a.major == b.major && a.minor == b.minor;
    }
    friend bool operator!=(const FirmwareVersion& a, const FirmwareVersion& b) noexcept {
        return !(a == b);
    }
};

// The initial research target is deliberately an exact match, not a range.
bool is_initial_target(const FirmwareVersion& version) noexcept;

} // namespace vh
