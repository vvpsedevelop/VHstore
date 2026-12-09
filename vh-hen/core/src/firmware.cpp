#include "vh/firmware.hpp"

#include <charconv>
#include <limits>

namespace vh {

std::optional<FirmwareVersion> FirmwareVersion::parse(std::string_view text) noexcept {
    const auto dot = text.find('.');
    if (dot == std::string_view::npos || dot == 0 || dot + 1 >= text.size()) {
        return std::nullopt;
    }
    if (text.find('.', dot + 1) != std::string_view::npos) {
        return std::nullopt;
    }

    unsigned major_value = 0;
    unsigned minor_value = 0;
    const auto major_result = std::from_chars(text.data(), text.data() + dot, major_value);
    const auto minor_result = std::from_chars(text.data() + dot + 1,
                                               text.data() + text.size(), minor_value);
    if (major_result.ec != std::errc{} || major_result.ptr != text.data() + dot ||
        minor_result.ec != std::errc{} || minor_result.ptr != text.data() + text.size() ||
        major_value > std::numeric_limits<std::uint16_t>::max() ||
        minor_value > std::numeric_limits<std::uint16_t>::max()) {
        return std::nullopt;
    }

    return FirmwareVersion{static_cast<std::uint16_t>(major_value),
                           static_cast<std::uint16_t>(minor_value)};
}

std::string FirmwareVersion::to_string() const {
    return std::to_string(major) + "." + std::to_string(minor);
}

bool is_initial_target(const FirmwareVersion& version) noexcept {
    return version == FirmwareVersion{14, 2};
}

} // namespace vh
