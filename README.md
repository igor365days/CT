# CT — Controller Platform

CT (COMMON) is the shared firmware platform for ESP32 controllers. This repository develops, tests and builds CT itself. The standalone firmware produced here does not include an APPLICATION.

## Platform boundary

The ecosystem has three layers:

1. **Hardware** — a concrete ESP32 target and its physical resources.
2. **CT (COMMON)** — controller lifecycle, configuration and storage, networking, HTTP server and authentication, transport services, OTA, diagnostics, and public APPLICATION APIs.
3. **APPLICATION** — product-specific behavior developed in a separate repository.

CT owns the system resources exposed by its public API. APPLICATION code must not bypass that API or directly control CT-owned resources.

The current runtime composition has one APPLICATION worker. Multi-application dispatch is not implemented and is not part of this baseline.

## Standalone CT firmware

The standalone composition uses `projects/ct_transition_v0_1/ct_application_binding.h`. It provides the generic lifecycle and callback contract with no concrete APPLICATION selected. CT remains operational; application callbacks are inert and the web page identifies that no application is selected.

Supported build targets:

| Target | Arduino FQBN | Partition |
|---|---|---|
| ESP32-C3 | `esp32:esp32:esp32c3` | `min_spiffs` |
| Classic ESP32 | `esp32:esp32:esp32` | `min_spiffs` |

Build profile in CI: Espressif Arduino core `3.3.12`.

The `CT platform validation` workflow runs native tests, checks the standalone source boundary, compiles both firmware targets, and uploads separate build artifacts. Artifacts are retained for 14 days.

## CT releases

Versioned standalone CT firmware is built and published by this repository only. See [docs/RELEASING.md](docs/RELEASING.md) for versioning, release assets, and verification limits. A release contains CT only; it does not include an APPLICATION.

## Repository layout

- `projects/ct_transition_v0_1/` — CT firmware source and standalone binding.
- `tests/native/` — native tests for CT contracts and services.
- `scripts/check_standalone_ct.sh` — guard against application-specific implementation leaking into CT firmware.
- `docs/` — architecture, release process, and current verification status.

## Engineering constraints

Keep Flash, static RAM, heap, stack, CPU, and persistent writes bounded. Do not add tasks, timers, polling, dynamic buffers, or dependencies without a concrete platform requirement. Preserve the CT / APPLICATION boundary and public API compatibility.

CI proves native test and compile results for the recorded toolchain and targets. It does not prove physical hardware behavior. Runtime heap/stack measurements and physical tests must be recorded separately.

## Current state

See [docs/STATUS.md](docs/STATUS.md) for the current main revision, CI runs, build profile, and remaining limitations.
