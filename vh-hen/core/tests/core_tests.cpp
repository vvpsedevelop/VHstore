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
        const auto diagnostics = vh::evaluate_feature(vh::Feature::Diagnostics, *target, false);
        expect(diagnostics.allowed, "read-only diagnostics allowed");

        const auto disabled = vh::evaluate_feature(vh::Feature::FtpServer, *target, false);
        expect(!disabled.allowed, "service disabled by default");

        const auto unimplemented = vh::evaluate_feature(vh::Feature::FtpServer, *target, true);
        expect(!unimplemented.allowed, "unimplemented service remains blocked");
    }

    if (wrong) {
        const auto unsupported = vh::evaluate_feature(vh::Feature::KernelPatches, *wrong, true);
        expect(!unsupported.allowed, "kernel patch denied on wrong firmware");
    }

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All VH safety-core tests passed\n";
    return EXIT_SUCCESS;
}
