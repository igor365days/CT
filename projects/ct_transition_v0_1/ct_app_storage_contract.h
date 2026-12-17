#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Bounds for the generic APPLICATION-owned NVS blob service.
// NVS keys are limited to 15 characters (excluding the terminator).
static const size_t COMMON_APP_STORAGE_KEY_MAX = 15;
static const size_t COMMON_APP_STORAGE_BLOB_MAX = 4096;

inline bool commonAppStorageKeyValid(const char* key)
{
    if (key == nullptr || key[0] == '\0') return false;
    for (size_t i = 0; i <= COMMON_APP_STORAGE_KEY_MAX; ++i)
    {
        if (key[i] == '\0') return i > 0;
    }
    return false;
}

inline bool commonAppStorageLengthValid(size_t length)
{
    return length > 0 && length <= COMMON_APP_STORAGE_BLOB_MAX;
}

// Read outcomes distinguish an absent key from an NVS or data error.
#ifndef COMMON_APP_STORAGE_READ_RESULT_DEFINED
#define COMMON_APP_STORAGE_READ_RESULT_DEFINED
enum class CommonAppStorageReadResult : uint8_t
{
    OK,
    NOT_FOUND,
    ERROR,
    BUFFER_TOO_SMALL
};
#endif
