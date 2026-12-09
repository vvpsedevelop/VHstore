#include "vh/feature_gate.hpp"
#include "vh/firmware.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
int failures = 0;

void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}
}

int main() {
    using vh::Feature;
    using vh::FirmwareVersion;

    const auto target = FirmwareVersion::parse("14.2");
    expect(target.has_value(), "parse target version");
    expect(target && vh::is_initial_target(*target), "recognize exact target");

    expect(!FirmwareVersion::parse("14"), "reject missing minor");
    expect(!FirmwareVersion::parse("14."), "reject empty minor");
    expect(!FirmwareVersion::parse(".2"), "reject empty major");
    expect(!FirmwareVersion::parse("14.2.1"), "reject extra component");
    expect(!FirmwareVersion::parse("14.x"), "reject non-numeric minor");
    expect(!FirmwareVersion::parse(" 14.2"), "reject leading whitespace");
    expect(!FirmwareVersion::parse("14.2 "), "reject trailing whitespace");
    expect(!FirmwareVersion::parse("999999.2"), "reject overflow");

    const auto wrong = FirmwareVersion::parse("13.0");
    expect(wrong && !vh::is_initial_target(*wrong), "reject other firmware");

    if (target) {
        const auto diagnostics = vh::evaluate_feature(Feature::Diagnostics, *target, false);
        expect(diagnostics.allowed, "read-only diagnostics allowed");

        for (const auto feature : {Feature::FtpServer, Feature::RemotePackageInstall,
                                   Feature::BinLoader, Feature::Klog,
                                   Feature::PluginLoader, Feature::KernelPatches}) {
            const auto* descriptor = vh::feature_descriptor(feature);
            expect(descriptor != nullptr, "runtime feature has catalog entry");
            expect(descriptor && !descriptor->enabled_by_default,
                   "runtime feature disabled by default");

            const auto disabled = vh::evaluate_feature(feature, *target, false);
            expect(!disabled.allowed, "runtime feature disabled without opt-in");

            const auto unreviewed = vh::evaluate_feature(feature, *target, true, true);
            expect(!unreviewed.allowed, "unreviewed runtime feature remains blocked");
        }

        const auto no_consent =
            vh::evaluate_feature(Feature::RemotePackageInstall, *target, true, false);
        expect(!no_consent.allowed, "persistent write denied without consent");

        const auto with_consent =
            vh::evaluate_feature(Feature::RemotePackageInstall, *target, true, true);
        expect(!with_consent.allowed, "consent does not bypass implementation review");

        const auto unknown = vh::evaluate_feature(static_cast<Feature>(999), *target, true);
        expect(!unknown.allowed, "unknown feature identifier fails closed");
    }

    if (wrong) {
        const auto unsupported = vh::evaluate_feature(Feature::KernelPatches, *wrong, true, true);
        expect(!unsupported.allowed, "kernel patch denied on wrong firmware");
    }

    expect(vh::feature_descriptor(Feature::Count) == nullptr,
           "count sentinel is not a valid feature");

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All VH safety-core tests passed\n";
    return EXIT_SUCCESS;
}
