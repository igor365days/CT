# Web administrator session security

## Policy

CT web-administrator sessions expire after 30 minutes without user activity. The deadline is enforced on the controller, not trusted to a browser-only timer. Successful password authentication starts a new session and initializes its activity timestamp.

The timeout is a compile-time CT policy constant. It is not stored in NVS and is not user-configurable in this implementation.

## Activity that refreshes the deadline

- Authenticated interactive protected HTTP requests.
- Explicit event-driven browser reports for pointer, keyboard, touch, input, change, form submission and scroll activity.

The browser limits explicit activity reports to one POST per minute. It does not run a periodic keepalive timer or background polling task. Reports are sent with same-origin credentials and keepalive so a normal navigation/form transition does not discard an in-flight report.

## Requests that do not refresh the deadline

- COMMON heap diagnostics (/common/heap).
- APPLICATION action-status polling (/application/action-status).
- OTA and restart recovery probes marked by the existing _ota / _restart request arguments.
- Requests to the public login page.

This prevents unattended diagnostics and lifecycle/recovery polling from keeping an administrative session alive.

## Expiry behavior

The server rejects a session when the unsigned elapsed time since the last activity reaches 30 minutes. The subtraction-based comparison is safe across the millis() counter rollover.

The explicit /session-activity endpoint returns HTTP 401 when the session has expired. The shared browser script then navigates to /login, preserving the current page as a safe GET return target. The login page itself never sends activity reports.

Existing protected POST handling remains unchanged: unauthenticated state-changing requests return to the controller settings page after login rather than replaying the POST as a GET.

## Security and compatibility boundaries

- Session tokens remain boot-scoped; a controller reboot invalidates the session.
- Password verification, cookie token comparison, NVS persistence and localization contracts are unchanged.
- The endpoint is protected by the same boot-scoped session cookie check.
- No APPLICATION API or lifecycle behavior changes.
- No extra FreeRTOS task, queue, timer, periodic polling, dynamic registry or persistent storage is introduced.

## Validation

Native source-regression tests check the timeout constant, wrap-safe expiry comparison, route exclusions, endpoint registration, login initialization, browser event list, report throttling, expiry redirect and login-page exclusion.

Firmware CI for ESP32-C3 and Classic ESP32, native tests, localization validation, CT + APPLICATION integration and main-baseline resource comparison are required on the exact PR merge candidate. Compile-time Flash/static RAM values must be reported separately from runtime Heap/Stack/CPU measurements.

Physical testing must separately verify login, expiry after inactivity, activity refresh before expiry, excluded background requests, safe redirect behavior, and operation after millis() rollover where practical. CI does not establish physical hardware behavior.
