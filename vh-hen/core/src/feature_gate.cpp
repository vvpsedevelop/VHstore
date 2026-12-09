#include "vh/feature_gate.hpp"

#include <array>
#include <cstddef>

namespace vh {
namespace {

constexpr std::array<FeatureDescriptor, 7> kFeatures{{
    {Feature::Diagnostics, "diagnostics", "Read-only diagnostics",
     true, false, false, false, true},
    {Feature::FtpServer, "ftp_server", "FTP server",
     false, false, false, false, false},
    {Feature::RemotePackageInstall, "remote_package_install", "Remote package install",
     false, true, true, false, false},
    {Feature::BinLoader, "binloader", "BinLoader",
     false, true, false, false, false},
    {Feature::Klog, "klog", "Kernel log",
     false, true, false, false, false},
    {Feature::PluginLoader, "plugin_loader", "Plugin loader",
     false, true, false, false, false},
    {Feature::KernelPatches, "kernel_patches", "Kernel patches",
     false, true, false, false, false},
}};

} // namespace

const FeatureDescriptor* feature_descriptor(Feature feature) noexcept {
    for (const auto& descriptor : kFeatures) {
        if (descriptor.feature == feature) {
            return &descriptor;
        }
    }
    return nullptr;
}

GateDecision evaluate_feature(Feature feature,
                              const FirmwareVersion& detected,
                              bool explicitly_enabled,
                              bool persistent_write_consent) noexcept {
    const auto* descriptor = feature_descriptor(feature);
    if (descriptor == nullptr) {
        return {false, "unknown feature identifier"};
    }

    if (descriptor->read_only) {
        return {true, "read-only diagnostics"};
    }
    if (!is_initial_target(detected)) {
        return {false, "firmware is not the exact validated target"};
    }
    if (!explicitly_enabled) {
        return {false, "feature is disabled by default"};
    }
    if (descriptor->writes_persistent_storage && !persistent_write_consent) {
        return {false, "explicit persistent-write consent is required"};
    }
    if (!descriptor->implementation_reviewed) {
        return {false, "feature has no reviewed implementation"};
    }

    return {false, "runtime activation is not implemented"};
}

} // namespace vh
