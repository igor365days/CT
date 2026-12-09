#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

class Preferences
{
public:
    bool begin(const char*, bool) { return true; }
    void end() {}
    uint32_t getUInt(const char*, uint32_t fallback) { return fallback; }
    uint16_t getUShort(const char*, uint16_t fallback) { return fallback; }
    size_t getString(const char*, char* destination, size_t capacity)
    {
        const char value[] = "192.168.1.100";
        if (destination == nullptr || capacity == 0) return 0;
        const size_t length = sizeof(value) - 1;
        const size_t copied = length < capacity - 1 ? length : capacity - 1;
        memcpy(destination, value, copied);
        destination[copied] = '\0';
        return copied;
    }
    size_t putUInt(const char*, uint32_t) { return sizeof(uint32_t); }
    size_t putUShort(const char*, uint16_t) { return sizeof(uint16_t); }
    size_t putString(const char*, const char* value) { return strlen(value); }
};
