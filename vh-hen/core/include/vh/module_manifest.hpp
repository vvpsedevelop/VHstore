#pragma once

#include "vh/firmware.hpp"

#include <cstdint>
#include <string_view>

namespace vh {

inline constexpr std::uint32_t kModuleAbiMajor = 1;
inline constexpr std::uint32_t kModuleAbiMinor = 0;

enum class ModuleCapability : std::uint32_t {
    None = 0,
    ReadOnlyDiagnostics = 1u << 0,
    NetworkService = 1u << 1,
    PersistentStorageWrite = 1u << 2,
    KernelAccess = 1u << 3,
    PluginManagement = 1u << 4
};

struct ModuleManifest {
    std::string_view id;
    std::string_view version;
    std::string_view firmware_min;
    std::string_view firmware_max;
    std::string_view sha256;
    std::uint32_t abi_major;
    std::uint32_t abi_minor;
    std::uint32_t capabilities;
    bool signed_by_trusted_key;
    bool reviewed;
    bool auto_start;
};

struct ManifestDecision {
    bool accepted;
    std::string_view reason;
};

// Validates metadata only. It never loads, maps, or executes a module.
ManifestDecision validate_module_manifest(const ModuleManifest& manifest,
                                          const FirmwareVersion& firmware,
                                          std::uint32_t host_abi_major,
                                          std::uint32_t host_abi_minor) noexcept;

} // namespace vh
