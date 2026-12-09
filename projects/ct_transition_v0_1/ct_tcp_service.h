#pragma once

#include <Arduino.h>
#include <WiFi.h>

// Generic COMMON-owned TCP client transport.
// One on-demand connection slot; no worker, timer, or persistent allocation.
// connect() is synchronous but bounded and must be called from APPLICATION
// worker context, never from the COMMON loop or an HTTP callback.

static const uint32_t COMMON_TCP_CONNECT_TIMEOUT_MAX_MS = 5000;

struct CommonTcpHandle
{
    uint32_t generation;
};

static WiFiClient commonTcpClient;
static bool commonTcpInUse = false;
static uint32_t commonTcpGeneration = 0;

static bool commonTcpHandleValid(const CommonTcpHandle& handle)
{
    return commonTcpInUse && handle.generation != 0 &&
        handle.generation == commonTcpGeneration;
}

inline bool commonTcpConnect(IPAddress address, uint16_t port,
                             uint32_t timeoutMs, CommonTcpHandle& handle)
{
    handle.generation = 0;
    if (commonTcpInUse || port == 0 || timeoutMs == 0 ||
        timeoutMs > COMMON_TCP_CONNECT_TIMEOUT_MAX_MS ||
        WiFi.status() != WL_CONNECTED)
        return false;

    commonTcpClient.stop();
    if (!commonTcpClient.connect(address, port, static_cast<int32_t>(timeoutMs)))
    {
        commonTcpClient.stop();
        return false;
    }

    ++commonTcpGeneration;
    if (commonTcpGeneration == 0) ++commonTcpGeneration;
    commonTcpInUse = true;
    handle.generation = commonTcpGeneration;
    return true;
}

inline bool commonTcpConnected(const CommonTcpHandle& handle, bool& connected)
{
    connected = false;
    if (!commonTcpHandleValid(handle)) return false;
    connected = commonTcpClient.connected();
    return true;
}

inline bool commonTcpAvailable(const CommonTcpHandle& handle, int& count)
{
    count = 0;
    if (!commonTcpHandleValid(handle)) return false;
    count = commonTcpClient.available();
    return true;
}

// Returns 0..255 for a received byte, -1 when no byte is available,
// and -2 for an invalid/released handle.
inline int commonTcpRead(const CommonTcpHandle& handle)
{
    if (!commonTcpHandleValid(handle)) return -2;
    return commonTcpClient.read();
}

// Writes directly from the caller's buffer; no transport-layer copy.
// A short write is returned to the caller and must not be treated as success.
inline size_t commonTcpWrite(const CommonTcpHandle& handle,
                             const uint8_t* data, size_t length)
{
    if (!commonTcpHandleValid(handle) || data == nullptr || length == 0)
        return 0;
    return commonTcpClient.write(data, length);
}

// Flushes buffered output without releasing the COMMON-owned connection.
inline bool commonTcpFlush(const CommonTcpHandle& handle)
{
    if (!commonTcpHandleValid(handle)) return false;
    commonTcpClient.flush();
    return true;
}

inline bool commonTcpRelease(CommonTcpHandle& handle)
{
    if (!commonTcpHandleValid(handle)) return false;
    commonTcpClient.stop();
    commonTcpInUse = false;
    handle.generation = 0;
    return true;
}
