#include <cassert>
#include <cstdint>
#include "../../projects/ct_transition_v0_1/ct_uart_service.h"

HardwareSerial Serial1;

int main()
{
    CommonUartHandle invalid = {};
    assert(!commonUartAcquire(static_cast<CommonUartPort>(2), invalid));

    CommonUartHandle first = {};
    assert(commonUartAcquire(CommonUartPort::UART1, first));
    assert(first.port == 1 && first.generation != 0);
    assert(Serial1.started && Serial1.baud == 9600);
    assert(Serial1.rxPin == 4 && Serial1.txPin == 3);

    CommonUartHandle second = {};
    assert(!commonUartAcquire(CommonUartPort::UART1, second));

    const uint8_t tx[] = {0x05, 0x11};
    assert(commonUartWrite(first, tx, sizeof(tx)) == sizeof(tx));
    assert(commonUartWrite(first, nullptr, sizeof(tx)) == 0);
    assert(commonUartWrite(first, tx, 0) == 0);
    assert(Serial1.txCount == sizeof(tx));
    assert(Serial1.tx[0] == 0x05 && Serial1.tx[1] == 0x11);

    Serial1.rx[0] = 0x06;
    Serial1.rxCount = 1;
    int available = 0;
    assert(commonUartAvailable(first, available) && available == 1);
    assert(commonUartRead(first) == 0x06);
    assert(commonUartRead(first) == -1);

    assert(commonUartRelease(first));
    assert(!Serial1.started);
    assert(first.port == 0 && first.generation == 0);
    assert(commonUartRead(first) == -2);
    assert(commonUartWrite(first, tx, sizeof(tx)) == 0);
    assert(!commonUartRelease(first));

    assert(commonUartAcquire(CommonUartPort::UART1, second));
    assert(commonUartRead(first) == -2); // stale handle remains invalid
    assert(commonUartRelease(second));
    return 0;
}
