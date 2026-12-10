# CT — current status

Last updated: 2026-12-10. GitHub is the source of truth.

## Repository and product

- Repository: `igor365days/CT`
- Primary branch: `main`
- PR #1 (ecosystem architecture documentation): merged.
- PR #2 (CT / APPLICATION web boundary): merged.
- PR #3 (standalone CT platform baseline): validation and review tracked in [the pull request](https://github.com/igor365days/CT/pull/3).

The repository's primary firmware product is standalone CT. It does not include a concrete APPLICATION and does not require ScalePrinter sources.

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

The source-boundary script checks firmware headers and sketch files for known ScalePrinter-specific identifiers. It is a targeted regression guard, not a formal proof that all possible application-specific logic is absent.

## Integration workflow transition

The CT repository temporarily retains a compatibility workflow that checks out ScalePrinter externally and compiles a combined image. This workflow is not part of the standalone CT product.

The intended next step is to make CT a versioned external dependency and move integration firmware compilation into ScalePrinter using a pinned CT tag or commit. Do not remove the CT-side integration workflow until the replacement in ScalePrinter passes for both targets.

## Resource and verification limits

CI results establish native test and compile outcomes for the recorded toolchain and targets. They do not establish physical hardware behavior.

Not measured by CI:
- runtime free heap, largest free block, task stack high-water marks, or CPU load;
- physical behavior on ESP32-C3 or Classic ESP32;
- Wi-Fi recovery, OTA, HTTP streaming, upload recovery, UART devices, scales, or printers on real hardware.

Previously recorded Flash and global RAM figures are compile-time measurements only, not runtime heap or stack measurements. No new resource measurements are claimed by this status update.

## Next steps

1. Complete review and merge of the standalone CT baseline.
2. Prepare and validate the first CT release/tag from a reviewed main revision.
3. Move integration firmware compilation into ScalePrinter using a pinned CT tag/SHA.
4. Remove the temporary CT-side integration workflow only after the ScalePrinter workflow passes for both targets.
5. Perform and record physical tests separately.
