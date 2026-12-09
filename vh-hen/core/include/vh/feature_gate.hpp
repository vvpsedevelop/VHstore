#pragma once

#include "vh/firmware.hpp"

#include <string_view>

namespace vh {

enum class Feature {
    Diagnostics,
    FtpServer,
    RemotePackageInstall,
    BinLoader,
    Klog,
    PluginLoader,
    KernelPatches,
    Count
};

struct FeatureDescriptor {
    Feature feature;
    std::string_view id;
    std::string_view title;
    bool read_only;
    bool requires_kernel;
    bool writes_persistent_storage;
    bool enabled_by_default;
    bool implementation_reviewed;
};

struct GateDecision {
    bool allowed;
    std::string_view reason;
};

// Returns nullptr for unknown enum values. The catalog is descriptive policy,
// not a service implementation or a PS4 payload.
const FeatureDescriptor* feature_descriptor(Feature feature) noexcept;

// No mutating/runtime feature is enabled by default. Persistent writes require
// a separate explicit consent flag; all runtime features remain blocked until
// their implementation has been reviewed and validated.
GateDecision evaluate_feature(Feature feature,
                              const FirmwareVersion& detected,
                              bool explicitly_enabled,
                              bool persistent_write_consent = false) noexcept;

} // namespace vh
