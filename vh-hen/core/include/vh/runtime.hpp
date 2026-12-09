#pragma once

#include <string_view>

namespace vh {

enum class RuntimeState {
    Dormant,
    Prepared,
    Active,
    Stopping,
    Stopped,
    Failed
};

struct TransitionDecision {
    bool allowed;
    RuntimeState next;
    std::string_view reason;
};

// Pure state-policy function. It performs no allocation, syscalls, or
// console operations. Stop and cleanup transitions remain available even
// when a feature gate denies activation.
TransitionDecision transition_runtime(RuntimeState current,
                                      RuntimeState requested,
                                      bool feature_gate_allowed,
                                      bool cleanup_confirmed) noexcept;

} // namespace vh
