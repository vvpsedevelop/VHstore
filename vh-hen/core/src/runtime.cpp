#include "vh/runtime.hpp"

namespace vh {
namespace {

bool known_state(RuntimeState state) noexcept {
    switch (state) {
    case RuntimeState::Dormant:
    case RuntimeState::Prepared:
    case RuntimeState::Active:
    case RuntimeState::Stopping:
    case RuntimeState::Stopped:
    case RuntimeState::Failed:
        return true;
    }
    return false;
}

} // namespace

TransitionDecision transition_runtime(RuntimeState current,
                                      RuntimeState requested,
                                      bool feature_gate_allowed,
                                      bool cleanup_confirmed) noexcept {
    // Reject corrupted or forward-version enum values before evaluating any
    // transition. Unknown states must never be interpreted as a valid state.
    if (!known_state(current) || !known_state(requested)) {
        return {false, current, "unknown runtime state"};
    }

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
