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
    KernelPatches
};

struct GateDecision {
    bool allowed;
    std::string_view reason;
};

// No feature is enabled by default. This library only evaluates policy;
// it does not execute payloads or modify the console.
GateDecision evaluate_feature(Feature feature,
                              const FirmwareVersion& detected,
                              bool explicitly_enabled) noexcept;

} // namespace vh
