# CT Project Context

## Current baseline
- Repository: `igor365days/CT`, default branch: `main`.
- Snapshot source: `igor365days/CT-Modular`, branch `feature/print-full-product-text-from-9d48cc`, source commit `1cc6022d222b39d77e9a84d1255b3139522e1034`.
- Current implementation: `projects/ct_transition_v0_1/`.
- Tests: `tests/native/` and `projects/ct_transition_v0_1/tests/`.

## Ecosystem model
1. Hardware platform: ESP32 controller and its physical resources.
2. CT (COMMON): one shared controller platform / controller operating-system layer. COMMON and CT are the same entity, not separate layers or products.
3. APPLICATION: application layer (ScalePrinter, ScaleServer, TesterRS, etc.).

CT owns lifecycle/runtime, hardware resource ownership, network, HTTP server, storage services, authentication, diagnostics, OTA, hardware/build profiles and public APIs. It must not contain application business logic.

## Application composition
Current implementation has one APPLICATION worker and current firmware composition selects one primary APPLICATION. Multiple applications on one controller remain a possible future extension, not a currently implemented feature. Do not build a scheduler prematurely; do not encode unnecessary permanent constraints that prevent a future extension.

## Development constraints
- APPLICATION uses documented public CT APIs only; CT must not depend on application headers or symbols.
- No duplicate Wi-Fi, HTTP, auth, OTA, storage, UART/GPIO ownership or generic TCP services.
- Minimize Flash, static RAM, runtime heap, largest-block loss, stack, CPU and background activity.
- Measure compile resources per target/build profile; runtime measurements are separate.
- Do not claim physical validation from CI.
- Normal OTA delivery uses an application image, not merged/full-flash images.

## Current status
See `docs/STATUS.md`. Start each task from the actual current HEAD and status, not the historical import snapshot.