#include "vh/module_manifest.hpp"

#include <cstddef>

namespace vh {
namespace {

bool valid_identifier(std::string_view value) noexcept {
    if (value.empty() || value.size() > 48) return false;
    for (const char ch : value) {
        const bool valid = (ch >= 'a' && ch <= 'z') ||
                           (ch >= '0' && ch <= '9') || ch == '_' || ch == '-';
        if (!valid) return false;
    }
    return true;
}

bool valid_semver(std::string_view value) noexcept {
    if (value.empty() || value.size() > 32) return false;
    bool has_digit = false;
    for (const char ch : value) {
        if (ch >= '0' && ch <= '9') has_digit = true;
        else if (ch != '.' && ch != '-' && ch != '+') return false;
    }
    return has_digit;
}

bool valid_sha256(std::string_view value) noexcept {
    if (value.size() != 64) return false;
    for (const char ch : value) {
        const bool hex = (ch >= '0' && ch <= '9') ||
                         (ch >= 'a' && ch <= 'f') ||
                         (ch >= 'A' && ch <= 'F');
        if (!hex) return false;
    }
    return true;
}

bool known_capabilities(std::uint32_t value) noexcept {
    constexpr std::uint32_t known =
        static_cast<std::uint32_t>(ModuleCapability::ReadOnlyDiagnostics) |
        static_cast<std::uint32_t>(ModuleCapability::NetworkService) |
        static_cast<std::uint32_t>(ModuleCapability::PersistentStorageWrite) |
        static_cast<std::uint32_t>(ModuleCapability::KernelAccess) |
        static_cast<std::uint32_t>(ModuleCapability::PluginManagement);
    return (value & ~known) == 0;
}

} // namespace

ManifestDecision validate_module_manifest(const ModuleManifest& manifest,
                                          const FirmwareVersion& firmware,
                                          std::uint32_t host_abi_major,
                                          std::uint32_t host_abi_minor) noexcept {
    if (!valid_identifier(manifest.id)) return {false, "invalid module identifier"};
    if (!valid_semver(manifest.version)) return {false, "invalid module version"};
    if (!valid_sha256(manifest.sha256)) return {false, "invalid SHA-256 digest format"};
    if (!known_capabilities(manifest.capabilities)) return {false, "unknown capability bit"};
    if (manifest.abi_major != host_abi_major) return {false, "incompatible ABI major"};
    if (manifest.abi_minor > host_abi_minor) return {false, "module requires newer ABI minor"};
    if (manifest.auto_start) return {false, "automatic module startup is prohibited"};
    if (!manifest.signed_by_trusted_key) return {false, "module signature is not trusted"};
    if (!manifest.reviewed) return {false, "module has not passed review"};

    const auto minimum = FirmwareVersion::parse(manifest.firmware_min);
    const auto maximum = FirmwareVersion::parse(manifest.firmware_max);
    if (!minimum || !maximum) return {false, "invalid firmware range"};
    if (minimum->major > maximum->major ||
        (minimum->major == maximum->major && minimum->minor > maximum->minor)) {
        return {false, "firmware range is inverted"};
    }
    if (firmware.major < minimum->major ||
        (firmware.major == minimum->major && firmware.minor < minimum->minor) ||
        firmware.major > maximum->major ||
        (firmware.major == maximum->major && firmware.minor > maximum->minor)) {
        return {false, "firmware is outside module range"};
    }

    return {true, "metadata accepted; execution is not part of this validator"};
}

} // namespace vh
