#pragma once
#include <stddef.h>
#include <stdint.h>

class HardwareSerial
{
public:
    bool started = false;
    uint32_t baud = 0;
    uint32_t config = 0;
    int8_t rxPin = -1;
    int8_t txPin = -1;
    uint8_t rx[16] = {};
    size_t rxCount = 0;
    uint8_t tx[32] = {};
    size_t txCount = 0;

    void begin(uint32_t b, uint32_t c, int8_t rx, int8_t tx)
    {
        started = true; baud = b; config = c; rxPin = rx; txPin = tx;
    }
    void end() { started = false; rxCount = 0; }
    int available() { return static_cast<int>(rxCount); }
    int read()
    {
        if (!rxCount) return -1;
        const int value = rx[0];
        for (size_t i = 1; i < rxCount; ++i) rx[i - 1] = rx[i];
        --rxCount;
        return value;
    }
    size_t write(const uint8_t* data, size_t length)
    {
        if (!started) return 0;
        if (length > sizeof(tx) - txCount) length = sizeof(tx) - txCount;
        for (size_t i = 0; i < length; ++i) tx[txCount++] = data[i];
        return length;
    }
    void flush() {}
};

extern HardwareSerial Serial1;
