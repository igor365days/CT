#include <cassert>
#include <cstdint>
#include <cstring>
#include "WiFi.h"
#include "../../projects/ct_transition_v0_1/ct_tcp_service.h"

WiFiClass WiFi;
bool WiFiClient::nextConnectResult = true;

int main()
{
    CommonTcpHandle handle = {99};
    const IPAddress printer(192, 168, 1, 100);

    WiFi.state = WL_DISCONNECTED;
    assert(!commonTcpConnect(printer, 9100, 1000, handle));
    assert(handle.generation == 0);

    WiFi.state = WL_CONNECTED;
    assert(!commonTcpConnect(printer, 0, 1000, handle));
    assert(!commonTcpConnect(printer, 9100, 0, handle));
    assert(!commonTcpConnect(printer, 9100,
        COMMON_TCP_CONNECT_TIMEOUT_MAX_MS + 1, handle));
    assert(handle.generation == 0);

    WiFiClient::nextConnectResult = false;
    assert(!commonTcpConnect(printer, 9100, 1200, handle));
    assert(handle.generation == 0);
    assert(!commonTcpInUse);

    WiFiClient::nextConnectResult = true;
    assert(commonTcpConnect(printer, 9100, 1200, handle));
    assert(handle.generation != 0);
    assert(commonTcpInUse);
    assert(commonTcpClient.lastAddress.bytes[0] == 192);
    assert(commonTcpClient.lastAddress.bytes[1] == 168);
    assert(commonTcpClient.lastAddress.bytes[2] == 1);
    assert(commonTcpClient.lastAddress.bytes[3] == 100);
    assert(commonTcpClient.lastPort == 9100);
    assert(commonTcpClient.lastTimeout == 1200);

    CommonTcpHandle second = {0};
    assert(!commonTcpConnect(printer, 9100, 1000, second));
    assert(second.generation == 0);

    bool connected = false;
    assert(commonTcpConnected(handle, connected));
    assert(connected);

    int available = -1;
    assert(commonTcpAvailable(handle, available));
    assert(available == 0);
    assert(commonTcpRead(handle) == -1);

    commonTcpClient.rx[0] = 0x41;
    commonTcpClient.rx[1] = 0x00;
    commonTcpClient.rxCount = 2;
    assert(commonTcpAvailable(handle, available));
    assert(available == 2);
    assert(commonTcpRead(handle) == 0x41);
    assert(commonTcpRead(handle) == 0x00);
    assert(commonTcpRead(handle) == -1);

    const uint8_t payload[] = {0x41, 0x42, 0x00, 0x43};
    commonTcpClient.maxWrite = 2;
    assert(commonTcpWrite(handle, payload, sizeof(payload)) == 2);
    assert(commonTcpClient.txCount == 2);
    assert(commonTcpClient.tx[0] == 0x41 && commonTcpClient.tx[1] == 0x42);
    assert(commonTcpFlush(handle));
    assert(commonTcpClient.flushCount == 1);
    assert(commonTcpWrite(handle, nullptr, 1) == 0);
    assert(commonTcpWrite(handle, payload, 0) == 0);

    // A remote close does not invalidate the local handle; the owner can
    // still release it deterministically.
    commonTcpClient.connectedState = false;
    assert(commonTcpConnected(handle, connected));
    assert(!connected);
    assert(commonTcpRelease(handle));
    assert(!commonTcpFlush(handle));
    assert(handle.generation == 0);
    assert(!commonTcpInUse);
    assert(!commonTcpConnected(handle, connected));
    assert(!commonTcpAvailable(handle, available));
    assert(commonTcpRead(handle) == -2);
    assert(commonTcpWrite(handle, payload, sizeof(payload)) == 0);
    assert(!commonTcpRelease(handle));

    // Reacquisition advances the generation; an old copied handle is stale.
    CommonTcpHandle oldHandle = {0};
    assert(commonTcpConnect(printer, 9100, 1500, oldHandle));
    const CommonTcpHandle stale = oldHandle;
    assert(commonTcpRelease(oldHandle));
    CommonTcpHandle fresh = {0};
    assert(commonTcpConnect(printer, 9100, 1500, fresh));
    assert(fresh.generation != stale.generation);
    assert(!commonTcpConnected(stale, connected));
    assert(commonTcpRelease(fresh));

    return 0;
}
