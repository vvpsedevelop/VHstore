#include "vh/runtime.hpp"

namespace vh {

TransitionDecision transition_runtime(RuntimeState current,
                                      RuntimeState requested,
                                      bool feature_gate_allowed,
                                      bool cleanup_confirmed) noexcept {
    if (current == requested) {
        return {false, current, "duplicate state transition"};
    }

    if (requested == RuntimeState::Failed &&
        current != RuntimeState::Dormant &&
        current != RuntimeState::Stopped &&
        current != RuntimeState::Failed) {
        return {true, RuntimeState::Failed, "runtime failure recorded"};
    }

    if (current == RuntimeState::Dormant &&
        requested == RuntimeState::Prepared) {
        if (!feature_gate_allowed) {
            return {false, current, "feature gate denied preparation"};
        }
        return {true, RuntimeState::Prepared, "preparation allowed"};
    }

    if (current == RuntimeState::Prepared &&
        requested == RuntimeState::Active) {
        if (!feature_gate_allowed) {
            return {false, current, "feature gate denied activation"};
        }
        return {true, RuntimeState::Active, "activation allowed"};
    }

    if (current == RuntimeState::Active &&
        requested == RuntimeState::Stopping) {
        return {true, RuntimeState::Stopping, "stop requested"};
    }

    if (current == RuntimeState::Stopping &&
        requested == RuntimeState::Stopped) {
        return {true, RuntimeState::Stopped, "shutdown completed"};
    }

    if ((current == RuntimeState::Stopped || current == RuntimeState::Failed) &&
        requested == RuntimeState::Dormant) {
        if (!cleanup_confirmed) {
            return {false, current, "cleanup is not confirmed"};
        }
        return {true, RuntimeState::Dormant, "cleanup confirmed"};
    }

    return {false, current, "invalid runtime state transition"};
}

} // namespace vh
