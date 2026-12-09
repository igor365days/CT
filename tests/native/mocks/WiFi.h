#pragma once
#include <stddef.h>
#include <stdint.h>

static const int WL_CONNECTED = 3;
static const int WL_DISCONNECTED = 6;

class IPAddress
{
public:
    uint8_t bytes[4];
    IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0)
    {
        bytes[0] = a; bytes[1] = b; bytes[2] = c; bytes[3] = d;
    }
    uint8_t operator[](size_t index) const { return bytes[index]; }
};

class WiFiClass
{
public:
    int state = WL_CONNECTED;
    int status() const { return state; }
};

extern WiFiClass WiFi;

class WiFiClient
{
public:
    static bool nextConnectResult;
    bool connectedState = false;
    uint16_t lastPort = 0;
    int32_t lastTimeout = 0;
    IPAddress lastAddress;
    uint8_t rx[16] = {};
    size_t rxCount = 0;
    uint8_t tx[32] = {};
    size_t txCount = 0;
    size_t maxWrite = sizeof(tx);
    uint8_t stopCount = 0;
    uint8_t flushCount = 0;

    int connect(IPAddress address, uint16_t port, int32_t timeout)
    {
        lastAddress = address;
        lastPort = port;
        lastTimeout = timeout;
        connectedState = nextConnectResult;
        return connectedState ? 1 : 0;
    }
    bool connected() const { return connectedState; }
    int available() const { return static_cast<int>(rxCount); }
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
        if (!connectedState || data == nullptr) return 0;
        if (length > maxWrite) length = maxWrite;
        if (length > sizeof(tx) - txCount) length = sizeof(tx) - txCount;
        for (size_t i = 0; i < length; ++i) tx[txCount++] = data[i];
        return length;
    }
    void flush() { ++flushCount; }
    void stop()
    {
        connectedState = false;
        rxCount = 0;
        ++stopCount;
    }
};
