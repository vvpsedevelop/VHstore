#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

// Strict, bounded, fixed-order metadata format. Views in the result refer to
// the caller-owned input buffer and must not outlive it.
inline constexpr std::size_t kMaxManifestBytes = 1024;

struct ParsedModuleManifest {
    std::string_view id;
    std::string_view version;
    std::string_view firmware_min;
    std::string_view firmware_max;
    std::string_view sha256;
    std::uint32_t abi_major{0};
    std::uint32_t abi_minor{0};
    std::uint32_t capabilities{0};
    bool auto_start{false};
};

enum class ManifestParseError {
    None,
    EmptyInput,
    TooLarge,
    InvalidHeader,
    InvalidLineEnding,
    MissingField,
    UnexpectedField,
    InvalidNumber
};

struct ManifestParseResult {
    bool ok{false};
    ParsedModuleManifest manifest{};
    ManifestParseError error{ManifestParseError::EmptyInput};
};

// Parses exactly the VH-MANIFEST/1 format documented in SIGNED-MANIFEST.md.
// It does not verify a signature, establish trust, or load a module.
ManifestParseResult parse_module_manifest(std::string_view bytes) noexcept;

} // namespace vh
