#include "vh/feature_gate.hpp"

namespace vh {

GateDecision evaluate_feature(Feature feature,
                              const FirmwareVersion& detected,
                              bool explicitly_enabled) noexcept {
    if (feature == Feature::Diagnostics) {
        return {true, "read-only diagnostics"};
    }
    if (!is_initial_target(detected)) {
        return {false, "firmware is not the exact validated target"};
    }
    if (!explicitly_enabled) {
        return {false, "feature is disabled by default"};
    }

    // No runtime feature has been implemented or validated on hardware.
    return {false, "feature has no reviewed implementation"};
}

} // namespace vh
