# CT — current status

Last updated: 2026-12-10. GitHub is the source of truth.

## Repository and product

- Repository: `igor365days/CT`
- Primary branch: `main`
- PR #1 (ecosystem architecture documentation): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): merged as `714647c43c1a9ede7d56c77e28bc8095577f4c03`.

The repository's primary firmware product is standalone CT. It does not include a concrete APPLICATION and does not require any APPLICATION sources.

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
- CI builds each target independently and uploads target-specific artifacts with 14-day retention.

The source-boundary script checks firmware headers and sketch files for known application-specific identifiers. It is a targeted regression guard, not a formal proof that all possible application-specific logic is absent.

## Standalone APPLICATION lifecycle change — PR #9

PR [#9 — Fix standalone CT APPLICATION lifecycle](https://github.com/igor365days/CT/pull/9) proposes an explicit no-APPLICATION runtime mode. This section describes the PR branch and is pending merge into `main`.

- The standalone binding defines `CT_HAS_APPLICATION=0`; concrete APPLICATION bindings retain the default `CT_HAS_APPLICATION=1`.
- The lifecycle model adds `NOT_SELECTED` to represent that no APPLICATION is linked. It is a terminal no-selection state; no APPLICATION lifecycle transition is valid from it.
- In standalone mode, CT skips APPLICATION configuration loading and does not create the APPLICATION lifecycle queue or FreeRTOS worker task.
- The standalone main loop skips APPLICATION lifecycle-report, task-exit, and heartbeat processing.
- The standalone firmware therefore does not invoke the empty APPLICATION setup/loop callbacks. The generic lifecycle/runtime path remains enabled for a concrete APPLICATION build.

Resource impact described by PR #9: standalone CT avoids the APPLICATION worker's 4096-byte FreeRTOS task stack and its lifecycle queue. The change adds no task, queue, timer, or dynamic buffer.

Validation for PR #9, head commit `f7b4360e1bfbe09c650dc99ede24d58fdccfdca0`:
- CT platform validation run [48564631558](https://github.com/igor365days/CT/actions/runs/48564631558): native tests and standalone ESP32-C3 / Classic ESP32 builds passed.
- CT + ScalePrinter integration run [48564633761](https://github.com/igor365days/CT/actions/runs/48564633761): integration builds for ESP32-C3 and Classic ESP32 passed.
- Physical validation of the lifecycle change is pending. CI compile success does not establish runtime behavior on physical controllers.

This section must be moved from pending-PR status to the current platform description after PR #9 is merged and its final main commit is verified.

## CT release process

The release process is defined in [RELEASING.md](RELEASING.md). The tag-triggered `CT release` workflow builds and publishes standalone CT firmware for both supported targets, along with build metadata and SHA-256 checksums.

The first stable version is planned as `v1.0.0`. No version tag or GitHub Release is created by this change. A release is created only after the release workflow is merged and a maintainer deliberately tags the reviewed CT commit.

## Temporary integration compatibility check

The CT repository still contains a temporary integration workflow that compiles CT with an external APPLICATION. This is a compatibility check, not part of the CT product or CT release. It will be retired only after the corresponding generic integration workflow in the APPLICATION repository is implemented and passes for both targets.

## Resource and verification limits

CI results establish native test and compile outcomes for the recorded toolchain and targets. They do not establish physical hardware behavior.

Not measured by CI:
- runtime free heap, largest free block, task stack high-water marks, or CPU load;
- physical behavior on ESP32-C3 or Classic ESP32;
- Wi-Fi recovery, OTA, HTTP streaming, upload recovery, UART devices, or attached peripherals on real hardware.

Previously recorded Flash and global RAM figures are compile-time measurements only, not runtime heap or stack measurements. No new runtime resource measurements are claimed by this status update.

## Next steps

1. Review and merge the CT release workflow and documentation.
2. Create tag `v1.0.0` on the approved CT commit to trigger the first release.
3. Verify all four persistent release assets and their checksums.
4. Move generic CT + APPLICATION integration firmware compilation into the relevant APPLICATION repository using a pinned CT tag/SHA.
5. Retire the temporary CT-side integration workflow only after the replacement passes for both targets.
6. Perform and record physical tests separately.
