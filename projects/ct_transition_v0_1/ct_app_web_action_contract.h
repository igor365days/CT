#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// One bounded COMMON -> APPLICATION web command. Name and payload are opaque to
// COMMON; APPLICATION owns their format, validation and response interpretation.
// The fixed response buffer is likewise opaque to COMMON.
static const size_t COMMON_APP_WEB_ACTION_NAME_MAX = 23;
static const size_t COMMON_APP_WEB_ACTION_PAYLOAD_MAX = 191;
static const size_t COMMON_APP_WEB_ACTION_RESPONSE_CAPACITY = 516;

enum class CommonApplicationWebActionState : uint8_t
{
    EMPTY,
    PENDING,
    PROCESSING,
    COMPLETED,
    FAILED
};

struct CommonApplicationWebAction
{
    uint32_t sequence;
    char name[COMMON_APP_WEB_ACTION_NAME_MAX + 1];
    char payload[COMMON_APP_WEB_ACTION_PAYLOAD_MAX + 1];
    size_t payloadLength;
};

inline bool commonAppWebActionNameValid(const char* name)
{
    if (name == nullptr || name[0] == '\0') return false;
    for (size_t i = 0; i <= COMMON_APP_WEB_ACTION_NAME_MAX; ++i)
    {
        const char c = name[i];
        if (c == '\0') return i > 0;
        const bool valid = (c >= 'a' && c <= 'z')
            || (c >= 'A' && c <= 'Z')
            || (c >= '0' && c <= '9')
            || c == '-' || c == '_';
        if (!valid) return false;
    }
    return false;
}

inline bool commonAppWebActionPayloadValid(const char* payload, size_t length)
{
    if (length > COMMON_APP_WEB_ACTION_PAYLOAD_MAX) return false;
    if (length > 0 && payload == nullptr) return false;
    if (payload != nullptr && memchr(payload, '\0', length) != nullptr) return false;
    return true;
}

inline bool commonAppWebActionPrepare(
    CommonApplicationWebAction& destination,
    uint32_t sequence,
    const char* name,
    const char* payload,
    size_t payloadLength)
{
    if (sequence == 0 || !commonAppWebActionNameValid(name)
        || !commonAppWebActionPayloadValid(payload, payloadLength))
        return false;

    const size_t nameLength = strlen(name);
    memcpy(destination.name, name, nameLength + 1);
    if (payloadLength > 0) memcpy(destination.payload, payload, payloadLength);
    destination.payload[payloadLength] = '\0';
    destination.payloadLength = payloadLength;
    destination.sequence = sequence;
    return true;
}
