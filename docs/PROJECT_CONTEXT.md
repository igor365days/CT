# CT Project Context

## Current repository baseline
- Repository: `igor365days/CT`
- Default branch: `main`
- Snapshot source: `igor365days/CT-Modular`, branch `feature/print-full-product-text-from-9d48cc`, commit `1cc6022d222b39d77e9a84d1255b3139522e1034`.
- Initial import commit: `d3ebc7f9e5f148fcf90ec728d87bed9596c98333`; follow-up tests/docs and CI are recorded in repository history.

## Project boundary
CT is the reusable controller platform. It owns system lifecycle, hardware ownership, network, one HTTP server, storage services, authentication, diagnostics, OTA, hardware/build profiles and public APIs.

CT must not contain scale/printer protocols, product data, label templates or other application business logic. An image contains one COMMON runtime and one selected APPLICATION.

## Source layout
- `projects/ct_transition_v0_1/` — current COMMON platform implementation.
- `tests/native/` and `projects/ct_transition_v0_1/tests/` — platform contract/runtime tests.
- `docs/` — platform engineering rules.

## Development constraints
- Preserve current behavior; small, reviewable changes.
- APPLICATION may use only documented COMMON public APIs.
- COMMON must not include or depend on APPLICATION headers.
- No duplicate server, Wi-Fi stack, auth, OTA, storage owner, physical UART/GPIO owner or background worker.
- Minimize Flash, static RAM, runtime heap, largest-block loss, stack, CPU and background activity.
- Measure compile resources on ESP32-C3 and Classic ESP32; runtime measurements are separate.
- Do not claim physical validation from CI.
- OTA application binary only for normal firmware updates; do not substitute merged/full-flash images.

## Initial status
This is a source snapshot imported from CT-Modular, not a history-preserving migration. CT-Modular remains the legacy combined development archive. Review the current CI results before relying on the initial workflow.
