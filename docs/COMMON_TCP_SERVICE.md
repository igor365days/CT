# CT TCP client service

## Ownership and purpose

CT owns the single active `WiFiClient` instance and its connection slot. APPLICATION owns the equipment protocol and decides when to connect, exchange bytes, and release the connection. APPLICATION code must use the CT public API; it must not instantiate or access the underlying `WiFiClient` or socket.

The service supports one on-demand connection at a time. A second acquisition is rejected. It creates no worker, timer, polling loop, history, or persistent transfer buffer.

## Public API

Implemented in `projects/ct_transition_v0_1/ct_tcp_service.h`:

- `commonTcpConnect(IPAddress address, uint16_t port, uint32_t timeoutMs, CommonTcpHandle& handle)`
- `commonTcpConnected(const CommonTcpHandle& handle, bool& connected)`
- `commonTcpAvailable(const CommonTcpHandle& handle, int& count)`
- `commonTcpRead(const CommonTcpHandle& handle)`
- `commonTcpWrite(const CommonTcpHandle& handle, const uint8_t* data, size_t length)`
- `commonTcpFlush(const CommonTcpHandle& handle)`
- `commonTcpRelease(CommonTcpHandle& handle)`

Handles contain a generation number. A released or stale handle cannot operate on a later connection.

## Bounds and behavior

- The initial endpoint API accepts an IP address; DNS hostname resolution is not included.
- Port must be non-zero.
- Connection timeout must be 1–5000 ms.
- Connect is synchronous and bounded. Call it from the APPLICATION worker, never from the CT loop or an HTTP callback.
- The API checks that Wi-Fi is connected before attempting a connection.
- Read returns 0–255 for a byte, -1 when no byte is available, and -2 for an invalid handle.
- Write uses the caller's buffer directly and returns the number of bytes accepted. A short write is not success; APPLICATION must handle it explicitly.
- Flush sends buffered output without releasing the connection.
- A remote disconnect leaves the handle owned until APPLICATION releases it.
- Release closes the socket and invalidates the handle.

## Resource rationale

The implementation adds one static `WiFiClient` object and fixed handle/generation state. Socket resources are acquired only on demand. No extra FreeRTOS task, timer, library, persistent buffer, or periodic background activity is introduced.

## Verification

Native tests cover disconnected Wi-Fi, invalid endpoint and timeout, connect failure, exclusive ownership, byte reads, partial writes, remote close, flush, release, and stale-handle rejection. The CT platform workflow compiles standalone CT for ESP32-C3 and Classic ESP32. The temporary external-APPLICATION compatibility workflow is separate from the standalone product.

Physical network behavior and equipment-protocol interoperability require separate hardware tests. A successful native mock test or firmware compile does not establish physical TCP behavior.
