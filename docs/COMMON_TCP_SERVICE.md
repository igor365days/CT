# COMMON TCP Client Service

Status: initial bounded client implementation; native contract tests and all four firmware composition/target builds passed at commit `d96f66b11a30daa216c21a7e2600c3758bdfdaa3` ([CI run #45390255795](https://github.com/igor365days/CT-Modular/actions/runs/45390255795)). This validates the COMMON wrapper contract and compilation, not physical printer communication.

## Ownership

- COMMON owns the `WiFiClient` instance and its single active connection slot.
- APPLICATION owns the equipment protocol and decides when to connect, exchange bytes and release the connection.
- APPLICATION must not instantiate or access `WiFiClient`, `WiFi`, or the socket directly.
- The service creates no task, timer, polling loop, history or dynamic application-side buffer.
- One connection is supported at a time. A second acquisition is rejected.

## Public API

Implemented in `projects/ct_transition_v0_1/ct_tcp_service.h`:

- `commonTcpConnect(IPAddress address, uint16_t port, uint32_t timeoutMs, CommonTcpHandle& handle)`
- `commonTcpConnected(const CommonTcpHandle& handle, bool& connected)`
- `commonTcpAvailable(const CommonTcpHandle& handle, int& count)`
- `commonTcpRead(const CommonTcpHandle& handle)`
- `commonTcpWrite(const CommonTcpHandle& handle, const uint8_t* data, size_t length)`
- `commonTcpRelease(CommonTcpHandle& handle)`

Handles contain a generation number. A released or stale handle cannot operate on a later connection.

## Bounds and behavior

- IP-address endpoint only; DNS hostname resolution is not part of this initial API.
- Port must be non-zero.
- Connection timeout must be 1–5000 ms.
- Connect is synchronous and bounded. Call it from the APPLICATION worker, never from the COMMON loop or an HTTP callback.
- The API checks that Wi-Fi is connected before attempting a connection.
- Read returns 0–255 for a byte, -1 when no byte is available and -2 for an invalid handle.
- Write uses the caller's buffer directly and returns the number of bytes accepted. A short write is not success; APPLICATION must handle it explicitly.
- A remote disconnect leaves the handle owned until APPLICATION releases it.
- Release closes the socket and invalidates the handle.

## Resource rationale

The implementation adds one static `WiFiClient` object and fixed handle/generation state. Socket resources are acquired only on demand. No extra FreeRTOS task, timer, library, persistent buffer or periodic background activity is introduced.

## Verification

Native tests cover Wi-Fi disconnected, invalid endpoint/timeout, connect failure, exclusive ownership, byte reads, partial writes, remote close, release and stale-handle rejection. CI must compile standalone CT and CT + ScalePrinter on Classic ESP32 and ESP32-C3.

Physical network behavior and printer communication are separate hardware acceptance tests. A successful compile/native mock test does not establish TCP interoperability with HPRT.

## Reuse of the verified legacy printer transport

The earlier ScalePrinter implementation in `Common_v0_33_BLE_ScalePrinter_v0_8.ino` contains the established HPRT raw-TCP send path:

- `WiFiClient::connect(printerIP, printerPort)`;
- one contiguous `write()` of the ZPL block;
- compare the returned byte count with the requested length;
- `flush()`, a 100 ms settling delay, then `stop()`;
- report failure when the connection fails or the write is short.

This is existing project evidence for the ESP32-to-HPRT transport pattern. The new CT implementation must preserve its externally relevant send/close/error semantics while moving socket ownership into COMMON. Do not repeat broad WiFiClient/TCP API experiments or create duplicate integration tests for behavior already established by this source.

The new native TCP tests are limited to behavior introduced by the COMMON abstraction: exclusive slot ownership, generation-checked handles, invalid arguments, bounded connect result handling, byte access, partial-write reporting and deterministic release. They do not attempt to simulate or prove real TCP delivery.

## Verification policy

Before adding tests or running new experiments, inspect the legacy COMMON/ScalePrinter sources and existing CI evidence. Reuse proven behavior directly where the architecture permits it. Add verification only for new code paths, changed ownership/lifecycle contracts, regressions, or hardware-dependent behavior that cannot be established from existing evidence. A successful CI run must not be repeated merely to reconfirm unchanged code.


## COMMON flush bridge and APPLICATION transport adapter

The COMMON API now exposes `commonTcpFlush(handle)`, which flushes the COMMON-owned client without exposing the client object. The native contract test checks valid-handle flush and rejection after release.

The ScalePrinter application binding provides the APPLICATION-side raw-block sender inline, avoiding an additional staged header and build-workflow change. It performs one contiguous write, checks the exact byte count, flushes, waits 100 ms, and releases the COMMON handle on every post-connect path. It does not create buffers, tasks, timers, or a second client. This is the legacy HPRT send/close sequence adapted to COMMON ownership; it is a transport primitive, not yet the complete label-print workflow.


## Two-form ZPL extraction

The legacy template contains two stored forms, `PRODUCT_NAME.ZPL` and `WORKING.ZPL`. The ScalePrinter ZPL locator returns offset/length ranges for each complete `^XA...^XZ` block in the original byte buffer. It performs no allocation and makes no form copies; the caller can pass the ranges directly to the COMMON TCP sender. The original three-session sequence and FN1–FN6 field assignment remain unchanged. The locator is only a bounded parser; template persistence/import and the full print workflow are separate increments.


## ScalePrinter two-form send sequence

`applications/scaleprinter/scaleprinter_printer_transport.h` now joins the zero-copy form locator to COMMON's TCP client. `sendStoredLabel()` validates both required stored forms before opening a socket, then sends PRODUCT_NAME.ZPL, WORKING.ZPL and the caller-supplied FN1–FN6 print command in three independent sessions. Each session preserves the legacy one-write length check, flush, 100 ms delay and release. The application supplies template bytes and the already-built print command; this adapter does not allocate or copy either. Call it only from the APPLICATION worker. Template import/storage, product fields and command construction remain the next functional increments.


## FN1–FN6 print command builder

`scaleprinter_print_command.h` builds the legacy print command directly into a caller-provided fixed buffer. It preserves the established field mapping: FN1 product name, FN3 composition, FN2 weight, FN4 price/kg, FN5 calculated sum, FN6 first 12 digits of VMN-13. UTF-8 text is converted directly to CP1251 bytes; no intermediate String objects are allocated. Weight is validated and converted to grams; VMN-13 uses prefix 22 and a six-digit product code. The caller owns the output buffer (768 bytes is the defined default capacity). This increment provides the command payload only; product data persistence and UI selection are still pending.
