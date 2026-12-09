#pragma once

#include <stddef.h>
#include <stdint.h>
#include <Preferences.h>
#include "ct_app_storage_contract.h"

// COMMON-owned, APP_ID-isolated blob storage.
// Call from task context only. No Preferences/NVS object escapes this API.
// Keys are limited to 15 characters; blobs are limited to 4096 bytes.

inline CommonAppStorageReadResult commonAppStorageReadResult(
    const char* key, void* destination, size_t capacity, size_t& actualLength)
{
    actualLength = 0;
    if (!commonAppStorageKeyValid(key) || destination == nullptr || capacity == 0)
        return CommonAppStorageReadResult::ERROR;

    Preferences storage;
    if (!storage.begin("application", true))
        return CommonAppStorageReadResult::ERROR;

    if (!storage.isKey(key))
    {
        storage.end();
        return CommonAppStorageReadResult::NOT_FOUND;
    }

    const size_t storedLength = storage.getBytesLength(key);
    if (!commonAppStorageLengthValid(storedLength))
    {
        storage.end();
        return CommonAppStorageReadResult::ERROR;
    }
    if (storedLength > capacity)
    {
        storage.end();
        return CommonAppStorageReadResult::BUFFER_TOO_SMALL;
    }

    const size_t readLength = storage.getBytes(key, destination, storedLength);
    storage.end();
    if (readLength != storedLength)
        return CommonAppStorageReadResult::ERROR;

    actualLength = readLength;
    return CommonAppStorageReadResult::OK;
}

inline bool commonAppStorageRead(const char* key, void* destination,
                                 size_t capacity, size_t& actualLength)
{
    return commonAppStorageReadResult(key, destination, capacity, actualLength)
        == CommonAppStorageReadResult::OK;
}

inline bool commonAppStorageWrite(const char* key, const void* source,
                                  size_t length)
{
    if (!commonAppStorageKeyValid(key) || source == nullptr ||
        !commonAppStorageLengthValid(length))
        return false;

    Preferences storage;
    if (!storage.begin("application", false)) return false;

    const size_t writtenLength = storage.putBytes(key, source, length);
    storage.end();
    return writtenLength == length;
}

inline bool commonAppStorageRemove(const char* key)
{
    if (!commonAppStorageKeyValid(key)) return false;

    Preferences storage;
    if (!storage.begin("application", false)) return false;

    const bool removed = !storage.isKey(key) || storage.remove(key);
    storage.end();
    return removed;
}
