#include "../ct_application_lifecycle.h"
#include "../ct_application_runtime_control.h"
#include "../ct_web_session.h"

#include <cassert>
#include <iostream>

static void testWebSessionIdleExpiryIsWrapSafe()
{
    const uint32_t timeoutMs = 30UL * 60UL * 1000UL;

    assert(!commonWebSessionIdleExpired(1000U, 1000U, timeoutMs));
    assert(!commonWebSessionIdleExpired(1000U + timeoutMs - 1U, 1000U, timeoutMs));
    assert(commonWebSessionIdleExpired(1000U + timeoutMs, 1000U, timeoutMs));

    // millis() wraps from UINT32_MAX to zero; elapsed subtraction remains valid.
    const uint32_t lastActivity = UINT32_MAX - 500U;
    assert(!commonWebSessionIdleExpired(lastActivity + timeoutMs - 1U,
                                        lastActivity, timeoutMs));
    assert(commonWebSessionIdleExpired(lastActivity + timeoutMs,
                                       lastActivity, timeoutMs));
}


static void testTransitionMatrix()
{
    const ApplicationLifecycleState states[] = {
        ApplicationLifecycleState::NOT_SELECTED,
        ApplicationLifecycleState::NOT_STARTED,
        ApplicationLifecycleState::STARTING,
        ApplicationLifecycleState::RUNNING,
        ApplicationLifecycleState::DEGRADED,
        ApplicationLifecycleState::FAULTED,
        ApplicationLifecycleState::STOPPED
    };

    const bool expected[7][7] = {
        { true,  false, false, false, false, false, false },
        { false, true,  true,  false, false, false, false },
        { false, false, true,  true,  true,  true,  true  },
        { false, false, false, true,  true,  true,  true  },
        { false, false, true,  true,  true,  true,  true  },
        { false, false, true,  false, false, true,  true  },
        { false, false, true,  false, false, true,  true  }
    };

    for (unsigned int current = 0; current < 7; ++current)
    {
        for (unsigned int next = 0; next < 7; ++next)
        {
            assert(commonIsValidApplicationTransition(
                states[current], states[next]) == expected[current][next]);
        }
    }

    const ApplicationLifecycleState invalid =
        static_cast<ApplicationLifecycleState>(255);

    assert(!commonIsValidApplicationTransition(
        invalid, ApplicationLifecycleState::STARTING));
    assert(!commonIsValidApplicationTransition(
        ApplicationLifecycleState::STARTING, invalid));
    assert(commonIsValidApplicationTransition(invalid, invalid));
}

static void testReportStateAndDiagnostics()
{
    ApplicationLifecycleState state = ApplicationLifecycleState::NOT_STARTED;
    int lastError = 0;
    uint32_t stateChangedAtMs = 0;

    // A valid state change updates state and timestamp.
    assert(commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::STARTING, 0, 100));
    assert(state == ApplicationLifecycleState::STARTING);
    assert(lastError == 0);
    assert(stateChangedAtMs == 100);

    // Positive application-defined errors are stored on valid reports.
    assert(commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::RUNNING, 17, 200));
    assert(state == ApplicationLifecycleState::RUNNING);
    assert(lastError == 17);
    assert(stateChangedAtMs == 200);

    // Same-state reports update the error but preserve state age.
    assert(commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::RUNNING, 0, 300));
    assert(state == ApplicationLifecycleState::RUNNING);
    assert(lastError == 0);
    assert(stateChangedAtMs == 200);

    // A negative error code is rejected without changing any stored value.
    assert(!commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::RUNNING, -1, 400));
    assert(state == ApplicationLifecycleState::RUNNING);
    assert(lastError == 0);
    assert(stateChangedAtMs == 200);

    // An invalid state transition is rejected without changing diagnostics.
    assert(!commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::NOT_STARTED, 23, 500));
    assert(state == ApplicationLifecycleState::RUNNING);
    assert(lastError == 0);
    assert(stateChangedAtMs == 200);

    // A valid transition updates the state age and stores its error code.
    assert(commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::DEGRADED, 31, 600));
    assert(state == ApplicationLifecycleState::DEGRADED);
    assert(lastError == 31);
    assert(stateChangedAtMs == 600);

    // Re-reporting the same state can replace the error without resetting age.
    assert(commonApplyApplicationStateReport(
        state, lastError, stateChangedAtMs,
        ApplicationLifecycleState::DEGRADED, 32, 700));
    assert(state == ApplicationLifecycleState::DEGRADED);
    assert(lastError == 32);
    assert(stateChangedAtMs == 600);
}


static void testStopCleanupFailureRemainsFaulted()
{
    ApplicationLifecycleState state = ApplicationLifecycleState::STARTING;
    int lastError = 0;
    uint32_t changedAt = 0;

    assert(commonApplyApplicationStateReport(
        state, lastError, changedAt,
        ApplicationLifecycleState::RUNNING, 0, 10));

    // The worker's STOPPED acknowledgement carries the cleanup error.
    assert(commonApplyApplicationStateReport(
        state, lastError, changedAt,
        ApplicationLifecycleState::STOPPED, 2004, 20));
    assert(state == ApplicationLifecycleState::STOPPED);
    assert(lastError == 2004);

    // COMMON then exposes the failed cleanup as the authoritative health state.
    assert(commonApplyApplicationStateReport(
        state, lastError, changedAt,
        ApplicationLifecycleState::FAULTED, 2004, 30));
    assert(state == ApplicationLifecycleState::FAULTED);
    assert(lastError == 2004);
    assert(changedAt == 30);
}

static void testRuntimeControlTransitions()
{
    ApplicationRuntimeControlState state =
        ApplicationRuntimeControlState::NOT_CREATED;
    ApplicationRuntimeControlState next =
        ApplicationRuntimeControlState::FAULTED;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::TASK_CREATED, next));
    assert(next == ApplicationRuntimeControlState::STARTING);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::SETUP_COMPLETED, next));
    assert(next == ApplicationRuntimeControlState::ACTIVE);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_STOP, next));
    assert(next == ApplicationRuntimeControlState::STOP_REQUESTED);
    state = next;

    // Restart must be rejected until cleanup has completed.
    assert(!commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_RESTART, next));
    assert(next == ApplicationRuntimeControlState::STOP_REQUESTED);

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::STOP_COMPLETED, next));
    assert(next == ApplicationRuntimeControlState::STOPPED);
    state = next;

    // Failed appStop() moves worker control to FAULTED before recovery.
    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::TASK_FAILED, next));
    assert(next == ApplicationRuntimeControlState::FAULTED);
    state = next;

    // Restart is an explicit recovery request from FAULTED.
    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_RESTART, next));
    assert(next == ApplicationRuntimeControlState::STARTING);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::SETUP_COMPLETED, next));
    assert(next == ApplicationRuntimeControlState::ACTIVE);
}

static void testRuntimeControlStopDuringSetupAndFailures()
{
    ApplicationRuntimeControlState state =
        ApplicationRuntimeControlState::NOT_CREATED;
    ApplicationRuntimeControlState next = state;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::TASK_CREATED, next));
    state = next;

    // Stop may be requested while appSetup() is still executing.
    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_STOP, next));
    assert(next == ApplicationRuntimeControlState::STOP_REQUESTED);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::STOP_COMPLETED, next));
    assert(next == ApplicationRuntimeControlState::STOPPED);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::TASK_FAILED, next));
    assert(next == ApplicationRuntimeControlState::FAULTED);
    state = next;

    assert(commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_RESTART, next));
    assert(next == ApplicationRuntimeControlState::STARTING);
    state = next;

    // A second restart request is rejected while recovery is already starting.
    assert(!commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::REQUEST_RESTART, next));
    assert(state == ApplicationRuntimeControlState::STARTING);

    next = ApplicationRuntimeControlState::ACTIVE;
    assert(!commonGetNextApplicationRuntimeControlState(
        state, ApplicationRuntimeControlEvent::STOP_COMPLETED, next));
    assert(next == ApplicationRuntimeControlState::ACTIVE);
}


static void testRestartTaskSelection()
{
    // Normal cooperative restart reuses the existing persistent worker.
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::STOPPED, true));
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::STOPPED, false));

    // A live worker in FAULTED may still be recovered by notification.
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::FAULTED, true));

    // An unexpectedly exited worker has no valid handle and must be recreated.
    assert(commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::FAULTED, false));

    // Other runtime states must never create an additional worker.
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::ACTIVE, false));
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::STARTING, false));
    assert(!commonApplicationRestartRequiresNewTask(
        ApplicationRuntimeControlState::NOT_CREATED, false));
}


int main()
{
    testWebSessionIdleExpiryIsWrapSafe();
    testTransitionMatrix();
    testReportStateAndDiagnostics();
    testStopCleanupFailureRemainsFaulted();
    testRuntimeControlTransitions();
    testRuntimeControlStopDuringSetupAndFailures();
    testRestartTaskSelection();

    std::cout << "APPLICATION lifecycle/runtime-control tests passed (transition matrix, diagnostics, cooperative stop/restart policy and replacement-task selection).\n";
    return 0;
}
