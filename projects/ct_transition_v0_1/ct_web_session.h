#ifndef CT_WEB_SESSION_H
#define CT_WEB_SESSION_H

#include <stdint.h>

// Unsigned subtraction keeps elapsed-time checks correct across millis()
// rollover. This helper is pure and compiles inline at the call site.
inline bool commonWebSessionIdleExpired(
    uint32_t nowMs,
    uint32_t lastActivityAtMs,
    uint32_t timeoutMs
)
{
    return static_cast<uint32_t>(nowMs - lastActivityAtMs) >= timeoutMs;
}

#endif // CT_WEB_SESSION_H
