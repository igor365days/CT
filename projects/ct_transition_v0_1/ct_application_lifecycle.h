#ifndef CT_APPLICATION_LIFECYCLE_H
#define CT_APPLICATION_LIFECYCLE_H

#include <stdint.h>

// APPLICATION lifecycle states shared by COMMON firmware and native tests.
enum class ApplicationLifecycleState : uint8_t
{
    NOT_SELECTED,
    NOT_STARTED,
    STARTING,
    RUNNING,
    DEGRADED,
    FAULTED,
    STOPPED
};

// Pure transition validator. Same-state reports are accepted, matching the
// COMMON reporting API contract. Unknown state values are rejected unless
// both values are identical (the same-state rule is preserved verbatim).
inline bool commonIsValidApplicationTransition(
    ApplicationLifecycleState current,
    ApplicationLifecycleState next
)
{
    if (current == next)
    {
        return true;
    }

    switch (current)
    {
        case ApplicationLifecycleState::NOT_SELECTED:
            return false;

        case ApplicationLifecycleState::NOT_STARTED:
            return next == ApplicationLifecycleState::STARTING;

        case ApplicationLifecycleState::STARTING:
            return next == ApplicationLifecycleState::RUNNING
                || next == ApplicationLifecycleState::DEGRADED
                || next == ApplicationLifecycleState::FAULTED
                || next == ApplicationLifecycleState::STOPPED;

        case ApplicationLifecycleState::RUNNING:
            return next == ApplicationLifecycleState::DEGRADED
                || next == ApplicationLifecycleState::FAULTED
                || next == ApplicationLifecycleState::STOPPED;

        case ApplicationLifecycleState::DEGRADED:
            return next == ApplicationLifecycleState::RUNNING
                || next == ApplicationLifecycleState::FAULTED
                || next == ApplicationLifecycleState::STOPPED
                || next == ApplicationLifecycleState::STARTING;

        case ApplicationLifecycleState::FAULTED:
            return next == ApplicationLifecycleState::STARTING
                || next == ApplicationLifecycleState::STOPPED;

        case ApplicationLifecycleState::STOPPED:
            return next == ApplicationLifecycleState::STARTING
                || next == ApplicationLifecycleState::FAULTED;

        default:
            return false;
    }
}

// Apply one COMMON-owned lifecycle report. This function is deterministic and
// platform-independent; 'nowMs' is supplied by the caller so state-age
// behavior can be tested without an ESP32 clock.
inline bool commonApplyApplicationStateReport(
    ApplicationLifecycleState& currentState,
    int& lastErrorCode,
    uint32_t& stateChangedAtMs,
    ApplicationLifecycleState nextState,
    int errorCode,
    uint32_t nowMs
)
{
    if (errorCode < 0)
    {
        return false;
    }

    if (!commonIsValidApplicationTransition(currentState, nextState))
    {
        return false;
    }

    if (currentState != nextState)
    {
        currentState = nextState;
        stateChangedAtMs = nowMs;
    }

    lastErrorCode = errorCode;
    return true;
}

#endif // CT_APPLICATION_LIFECYCLE_H
