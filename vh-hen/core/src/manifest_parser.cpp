#include "vh/manifest_parser.hpp"

#include <array>
#include <limits>

namespace vh {
namespace {

bool parse_u32(std::string_view value, std::uint32_t& out) noexcept {
    if (value.empty()) return false;
    if (value.size() > 1u && value.front() == '0') return false;
    std::uint32_t result = 0;
    for (const char ch : value) {
        if (ch < '0' || ch > '9') return false;
        const auto digit = static_cast<std::uint32_t>(ch - '0');
        if (result > (std::numeric_limits<std::uint32_t>::max() - digit) / 10u)
            return false;
        result = result * 10u + digit;
    }
    out = result;
    return true;
}

ManifestParseResult failure(ManifestParseError error) noexcept {
    ManifestParseResult result{};
    result.error = error;
    return result;
}

} // namespace

ManifestParseResult parse_module_manifest(std::string_view bytes) noexcept {
    if (bytes.empty()) return failure(ManifestParseError::EmptyInput);
    if (bytes.size() > kMaxManifestBytes) return failure(ManifestParseError::TooLarge);
    if (bytes.back() != '\n') return failure(ManifestParseError::InvalidLineEnding);
    for (const unsigned char ch : bytes) {
        if (ch != '\n' && (ch < 0x20u || ch > 0x7eu))
            return failure(ManifestParseError::InvalidLineEnding);
    }

    std::array<std::string_view, 10> lines{};
    std::size_t line_count = 0;
    std::size_t start = 0;
    while (start < bytes.size()) {
        const auto end = bytes.find('\n', start);
        if (end == std::string_view::npos)
            return failure(ManifestParseError::InvalidLineEnding);
        if (line_count >= lines.size())
            return failure(ManifestParseError::UnexpectedField);
        lines[line_count++] = bytes.substr(start, end - start);
        start = end + 1u;
    }
    if (line_count != lines.size())
        return failure(ManifestParseError::MissingField);
    if (lines[0] != "VH-MANIFEST/1")
        return failure(ManifestParseError::InvalidHeader);

    constexpr std::array<std::string_view, 9> keys{{
        "id=", "version=", "firmware_min=", "firmware_max=", "sha256=",
        "abi_major=", "abi_minor=", "capabilities=", "auto_start="
    }};
    std::array<std::string_view, 9> values{};
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const auto line = lines[i + 1u];
        if (line.size() <= keys[i].size() ||
            line.substr(0, keys[i].size()) != keys[i])
            return failure(ManifestParseError::UnexpectedField);
        values[i] = line.substr(keys[i].size());
    }

    ParsedModuleManifest parsed{};
    parsed.id = values[0];
    parsed.version = values[1];
    parsed.firmware_min = values[2];
    parsed.firmware_max = values[3];
    parsed.sha256 = values[4];
    if (!parse_u32(values[5], parsed.abi_major) ||
        !parse_u32(values[6], parsed.abi_minor) ||
        !parse_u32(values[7], parsed.capabilities))
        return failure(ManifestParseError::InvalidNumber);
    if (values[8] == "0") parsed.auto_start = false;
    else if (values[8] == "1") parsed.auto_start = true;
    else return failure(ManifestParseError::InvalidNumber);

    ManifestParseResult result{};
    result.ok = true;
    result.manifest = parsed;
    result.error = ManifestParseError::None;
    return result;
}

} // namespace vh
