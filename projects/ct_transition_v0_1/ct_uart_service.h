#pragma once

#include <Arduino.h>
#include <HardwareSerial.h>
#include "ct_hardware_profile.h"
#include "ct_connection_settings.h"

// Generic COMMON-owned logical UART service.
// One UART1 instance is exposed; its physical pins come only from the
// selected COMMON hardware profile. All calls are task-context APIs.

enum class CommonUartPort : uint8_t
{
    UART1 = 1
};

struct CommonUartHandle
{
    uint8_t port;
    uint32_t generation;
};

static HardwareSerial& commonUart1 = Serial1;
static bool commonUart1InUse = false;
static uint32_t commonUart1Generation = 0;

static bool commonUartHandleValid(const CommonUartHandle& handle)
{
    return commonUart1InUse
        && handle.port == static_cast<uint8_t>(CommonUartPort::UART1)
        && handle.generation != 0
        && handle.generation == commonUart1Generation;
}

bool commonUartAcquire(CommonUartPort port, CommonUartHandle& handle)
{
    handle = {0, 0};

    if (port != CommonUartPort::UART1 || commonUart1InUse) return false;
    const CommonConnectionSettings* settings = commonGetConnectionSettings();
    if (settings == nullptr) return false;

#if CT_HW_UART1_SUPPORTED
    ++commonUart1Generation;
    if (commonUart1Generation == 0) ++commonUart1Generation;

    commonUart1.begin(settings->uartBaud, SERIAL_8N1,
                      settings->uartRxPin, settings->uartTxPin);
    commonUart1InUse = true;
    handle.port = static_cast<uint8_t>(CommonUartPort::UART1);
    handle.generation = commonUart1Generation;
    return true;
#else
    return false;
#endif
}

bool commonUartAvailable(const CommonUartHandle& handle, int& count)
{
    count = 0;
    if (!commonUartHandleValid(handle)) return false;
    count = commonUart1.available();
    return true;
}

// Returns 0..255 for a received byte, -1 when no byte is available,
// and -2 for an invalid/released handle.
int commonUartRead(const CommonUartHandle& handle)
{
    if (!commonUartHandleValid(handle)) return -2;
    return commonUart1.read();
}

// Writes exactly the supplied bytes; no temporary copy or heap allocation.
size_t commonUartWrite(const CommonUartHandle& handle,
                       const uint8_t* data, size_t length)
{
    if (!commonUartHandleValid(handle) || (data == nullptr && length != 0))
        return 0;
    if (length == 0) return 0;
    return commonUart1.write(data, length);
}

bool commonUartRelease(CommonUartHandle& handle)
{
    if (!commonUartHandleValid(handle)) return false;
    commonUart1.flush();
    commonUart1.end();
    commonUart1InUse = false;
    handle = {0, 0};
    return true;
}
