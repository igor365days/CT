# CT — current status

Last updated: 2026-12-10. GitHub is the source of truth.

## Repository and product

- Repository: `igor365days/CT`
- Primary branch: `main`
- PR #1 (ecosystem architecture documentation): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): merged as `714647c43c1a9ede7d56c77e28bc8095577f4c03`.
- PR #4 (standalone CT release pipeline): merged as `0e95d6bdb0140da6712e95dbabd75f0ddfac1c10`.

The primary firmware product is standalone CT. It does not include a concrete APPLICATION and does not require APPLICATION sources.

## Platform boundary

- Hardware is the concrete ESP32 target and its physical resources.
- CT (COMMON) owns controller lifecycle, configuration and storage, networking, HTTP server and authentication, transport services, OTA, diagnostics, and public APPLICATION APIs.
- APPLICATION owns product-specific behavior in its own repository and uses CT through the public API.

The current runtime composition supports one APPLICATION worker. A multi-application dispatcher is not implemented.

## Standalone firmware

- Source: `projects/ct_transition_v0_1/`
- Generic no-APPLICATION binding: `ct_application_binding.h`
- Boundary regression check: `scripts/check_standalone_ct.sh`
- Supported targets: ESP32-C3 and Classic ESP32.
- Build profile: Espressif Arduino core `3.3.12`, partition `min_spiffs`.

## Release policy

The governing rules are in [RELEASING.md](RELEASING.md).

- Versioning: Semantic Versioning `MAJOR.MINOR.PATCH`, shared by all supported targets.
- Development builds are identified by commit SHA and CI run, not by stable version tags.
- RC versions use SemVer prerelease identifiers (for example `v1.0.0-rc.1`); the current stable release workflow does not publish RCs.
- Stable release tags are immutable and are created only on an approved commit after mandatory CI passes for both targets.
- **Physical hardware tests are separate from the stable release gate.** A successful CI run is sufficient for the release gate; physical testing can be recorded independently before or after publication.
- Never describe a release as hardware-validated without separate successful hardware-test evidence.

## CI and verification limits

Mandatory stable-release CI:
- native CT contract tests;
- standalone source-boundary check;
- standalone ESP32-C3 firmware compile;
- standalone Classic ESP32 firmware compile;
- build metadata and SHA-256 generation;
- verification that the four release assets are published and checksums match.

CI does not establish physical hardware behavior or runtime heap/stack margins. Physical Wi-Fi recovery, WebServer/authentication, storage recovery, OTA behavior, peripherals, runtime Heap/Stack and CPU tests remain separately tracked.

Previously recorded Flash/global RAM figures are compile-time measurements only. No runtime resource measurements are claimed here.

## Release state

- First intended stable version: `v1.0.0`.
- GitHub Release and stable tag: not yet verified as published.
- Physical hardware validation: separate activity; status must be recorded per target and must not block stable publication.

## Next steps

1. Merge the approved release-policy update.
2. Verify current main HEAD and mandatory CI on the exact intended release commit.
3. Create the stable tag only after the CI gate passes.
4. Verify the four release assets and SHA-256 values.
5. Track physical hardware tests separately for ESP32-C3 and Classic ESP32.
6. Move generic CT + APPLICATION integration firmware compilation into the relevant APPLICATION repository using a pinned CT tag/SHA; retire the temporary CT-side integration workflow only after the replacement passes.
