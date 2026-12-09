#ifndef CT_APPLICATION_RUNTIME_CONTROL_H
#define CT_APPLICATION_RUNTIME_CONTROL_H

#include <stdint.h>

// Internal COMMON-owned state of the persistent APPLICATION worker.
// This is separate from ApplicationLifecycleState: ACTIVE describes worker
// control flow, not application health.
enum class ApplicationRuntimeControlState : uint8_t
{
    NOT_CREATED,
    STARTING,
    ACTIVE,
    STOP_REQUESTED,
    STOPPED,
    FAULTED
};

enum class ApplicationRuntimeControlEvent : uint8_t
{
    TASK_CREATED,
    SETUP_COMPLETED,
    REQUEST_STOP,
    STOP_COMPLETED,
    REQUEST_RESTART,
    TASK_FAILED
};

// Pure transition policy. It does not perform FreeRTOS operations and can be
// tested natively. The caller commits 'nextState' only when true is returned.
inline bool commonGetNextApplicationRuntimeControlState(
    ApplicationRuntimeControlState current,
    ApplicationRuntimeControlEvent event,
    ApplicationRuntimeControlState& nextState
)
{
    ApplicationRuntimeControlState candidate = current;

    switch (event)
    {
        case ApplicationRuntimeControlEvent::TASK_CREATED:
            if (current != ApplicationRuntimeControlState::NOT_CREATED)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::STARTING;
            break;

        case ApplicationRuntimeControlEvent::SETUP_COMPLETED:
            if (current != ApplicationRuntimeControlState::STARTING)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::ACTIVE;
            break;

        case ApplicationRuntimeControlEvent::REQUEST_STOP:
            if (current != ApplicationRuntimeControlState::STARTING
                && current != ApplicationRuntimeControlState::ACTIVE)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::STOP_REQUESTED;
            break;

        case ApplicationRuntimeControlEvent::STOP_COMPLETED:
            if (current != ApplicationRuntimeControlState::STOP_REQUESTED)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::STOPPED;
            break;

        case ApplicationRuntimeControlEvent::REQUEST_RESTART:
            if (current != ApplicationRuntimeControlState::STOPPED
                && current != ApplicationRuntimeControlState::FAULTED)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::STARTING;
            break;

        case ApplicationRuntimeControlEvent::TASK_FAILED:
            if (current == ApplicationRuntimeControlState::NOT_CREATED
                || current == ApplicationRuntimeControlState::FAULTED)
            {
                return false;
            }
            candidate = ApplicationRuntimeControlState::FAULTED;
            break;

        default:
            return false;
    }

    nextState = candidate;
    return true;
}

 
// A cooperative restart reuses the persistent worker. An unexpected task exit
// clears its handle, so FAULTED + no handle requires creating a replacement.
inline bool commonApplicationRestartRequiresNewTask(
    ApplicationRuntimeControlState state,
    bool taskHandleAvailable
)
{
    return state == ApplicationRuntimeControlState::FAULTED
        && !taskHandleAvailable;
}

#endif // CT_APPLICATION_RUNTIME_CONTROL_H
